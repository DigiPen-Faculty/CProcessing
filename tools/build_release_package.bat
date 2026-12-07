@ECHO off
REM SPDX-License-Identifier: MIT
REM Copyright (c) 2024-2026 DigiPen Institute of Technology and CProcessing contributors

REM CProcessing - automate build and prepare release files

SETLOCAL
REM every path below is relative to the repository root, whatever the current folder is
CD /D "%~dp0.."
GOTO :init

:header
    ECHO %__NAME%
    ECHO CProcessing - script to automate build and prepare release files.
    ECHO.
    GOTO :eof

:usage
    ECHO USAGE:
    ECHO   %__BAT_NAME% [flags]
	ECHO.  Example:
	ECHO.  %__BAT_NAME% -r all -c -z
    ECHO.
    ECHO.  /?, --help           show this help
    ECHO.  /d, --debug          show debug output
	ECHO.  /b, --build target   build "all" or specifiy a target and platform, "Debug|x64"
	ECHO.  /r, --rebuild target rebuild "all" or specifiy a target and platform, "Debug|x64"
	ECHO.  /c, --copy           copy the inc and lib files to the Empty project
	ECHO.  /z, --zip            zip the Empty project into a release package
    GOTO :eof

:argument_issue
    CALL :header
    CALL :usage
    ECHO.
	IF DEFINED CP_Script_Unrecognized (
		ECHO **  Unrecognized argument: "%CP_Script_Unrecognized%"  **
		ECHO.
		GOTO :eof
	)
    IF NOT DEFINED CP_Script_EmptyArgs (
		ECHO **  No arguments specified  **
	)
    ECHO.
    GOTO :eof

:init
    SET "__NAME=%~n0"
    set "__BAT_NAME=%~nx0"

    SET "CP_Script_Debug="
	SET "CP_Script_Build="
	SET "CP_Script_Rebuild="
    SET "CP_Script_Copy="
	SET "CP_Script_Zip="
    SET "CP_Script_Unrecognized="
	SET "CP_Script_EmptyArgs="

:parse
    IF "%~1"=="" GOTO :validate
	
	IF NOT DEFINED CP_Script_EmptyArgs        SET "CP_Script_EmptyArgs=no"

    IF /i "%~1"=="/?"         CALL :header & CALL :usage "%~2" & GOTO :end
    IF /i "%~1"=="-?"         CALL :header & CALL :usage "%~2" & GOTO :end
    IF /i "%~1"=="-h"         CALL :header & CALL :usage "%~2" & GOTO :end
    IF /i "%~1"=="--help"     CALL :header & CALL :usage "%~2" & GOTO :end

    IF /i "%~1"=="/d"         SET "CP_Script_Debug=yes"    & SHIFT & GOTO :parse
    IF /i "%~1"=="-d"         SET "CP_Script_Debug=yes"    & SHIFT & GOTO :parse
    IF /i "%~1"=="--debug"    SET "CP_Script_Debug=yes"    & SHIFT & GOTO :parse

    IF /i "%~1"=="/b"         SET "CP_Script_Build=%~2"    & SHIFT & SHIFT & GOTO :parse
    IF /i "%~1"=="-b"         SET "CP_Script_Build=%~2"    & SHIFT & SHIFT & GOTO :parse
    IF /i "%~1"=="--build"    SET "CP_Script_Build=%~2"    & SHIFT & SHIFT & GOTO :parse

    IF /i "%~1"=="/r"         SET "CP_Script_Rebuild=%~2"  & SHIFT & SHIFT & GOTO :parse
    IF /i "%~1"=="-r"         SET "CP_Script_Rebuild=%~2"  & SHIFT & SHIFT & GOTO :parse
    IF /i "%~1"=="--rebuild"  SET "CP_Script_Rebuild=%~2"  & SHIFT & SHIFT & GOTO :parse

    IF /i "%~1"=="/c"         SET "CP_Script_Copy=yes"     & SHIFT & GOTO :parse
    IF /i "%~1"=="-c"         SET "CP_Script_Copy=yes"     & SHIFT & GOTO :parse
    IF /i "%~1"=="--copy"     SET "CP_Script_Copy=yes"     & SHIFT & GOTO :parse

    IF /i "%~1"=="/z"         SET "CP_Script_Zip=yes"      & SHIFT & GOTO :parse
    IF /i "%~1"=="-z"         SET "CP_Script_Zip=yes"      & SHIFT & GOTO :parse
    IF /i "%~1"=="--zip"      SET "CP_Script_Zip=yes"      & SHIFT & GOTO :parse

    IF NOT DEFINED CP_Script_Unrecognized     SET "CP_Script_Unrecognized=%~1"    & SHIFT & GOTO :validate

    SHIFT
    GOTO :parse

:validate
	IF NOT DEFINED CP_Script_EmptyArgs CALL :argument_issue & GOTO :fail
	IF DEFINED CP_Script_Unrecognized CALL :argument_issue & GOTO :fail

:main
	IF DEFINED CP_Script_Debug (
		@ECHO ON
		ECHO **  Debug output is enabled  **
	)

	SET "CP_Script_BuildFlag="
	SET "CP_Script_BuildTarget="

	IF DEFINED CP_Script_Build (
		SET "CP_Script_BuildFlag=build"
		SET "CP_Script_BuildTarget=%CP_Script_Build%"
	)
	IF DEFINED CP_Script_Rebuild (
		IF DEFINED CP_Script_Build ECHO **  Both Build and Rebuild arguments found, defaulting to Rebuild  **
		SET "CP_Script_BuildFlag=rebuild"
		SET "CP_Script_BuildTarget=%CP_Script_Rebuild%"
	)

	REM every failure below stops the script with exit code 1, so a package
	REM is never written without its libraries (CI runs this script too)
	IF DEFINED CP_Script_BuildTarget (
		WHERE devenv >nul 2>nul || (
			ECHO **  devenv not found: run this from a Developer Command Prompt for VS 2026  **
			GOTO :fail
		)
	)

	IF "%CP_Script_BuildTarget%"=="all" (
		ECHO.
		ECHO **  Building all targets and platforms  **
		FOR %%t in ("Debug|x86" "Release|x86" "Debug|x64" "Release|x64") do (
			ECHO.
			ECHO Calling devenv with the following parameters: /%CP_Script_BuildFlag% %%t
			devenv .\CProcessing.sln /%CP_Script_BuildFlag% %%t || (
				ECHO **  The build failed: %%t  **
				GOTO :fail
			)
		)
	) ELSE IF DEFINED CP_Script_BuildTarget (
		ECHO.
		ECHO Building specific target platform, devenv parameters: /%CP_Script_BuildFlag% "%CP_Script_BuildTarget%"
		devenv .\CProcessing.sln /%CP_Script_BuildFlag% "%CP_Script_BuildTarget%" || (
			ECHO **  The build failed  **
			GOTO :fail
		)
	)

	IF DEFINED CP_Script_Copy (
		ECHO.
		ECHO **  Copying inc and lib to the Empty project  **
		CALL :require_libs .\CProcessing
		IF ERRORLEVEL 1 GOTO :fail
		REM collect inc and lib folders and remove extra files

		IF EXIST .\CProcessingOutput RMDIR .\CProcessingOutput /s /q
		MKDIR .\CProcessingOutput
		XCOPY .\CProcessing\inc\cprocessing*.h .\CProcessingOutput\inc\ /r /y /q
		XCOPY .\CProcessing\lib\* .\CProcessingOutput\lib\ /s /r /y /q
		REM the built-in default font's license must travel with the library
		COPY .\templates\vs\assets\Exo2_license.txt .\CProcessingOutput\ /y
		REM keep only the .dll and .lib files
		FOR %%a in (x64 x86) do (
			FOR %%e in (exp iobj ipdb pdb ilk) do (
				IF EXIST .\CProcessingOutput\lib\%%a\*.%%e DEL .\CProcessingOutput\lib\%%a\*.%%e
			)
		)

		REM clear empty project and copy latest inc and lib to the Empty project
		IF EXIST .\templates\vs\CProcessing\ RMDIR .\templates\vs\CProcessing\ /s /q
		MKDIR .\templates\vs\CProcessing\
		XCOPY .\CProcessingOutput\* .\templates\vs\CProcessing\ /s /r /y /q
	)

	IF DEFINED CP_Script_Zip (
		ECHO.
		ECHO ** Zip Empty project and save to Releases **

		REM remove the last package first, so a failure leaves no old zip behind
		IF EXIST .\Releases RMDIR .\Releases /s /q
		CALL :require_libs .\templates\vs\CProcessing
		IF ERRORLEVEL 1 GOTO :fail
		MKDIR .\Releases\CProcessingTemplate\
		FOR %%i in (assets\ CProcessing\) do (
			XCOPY ".\templates\vs\%%i" ".\Releases\CProcessingTemplate\%%i" /s /y /q
		)
		FOR %%i in (main.c gamestate_template.c gamestate_template.h MyGame.sln MyGame.vcxproj MyGame.rc icon.ico README.md .editorconfig) do (
			XCOPY ".\templates\vs\%%i" ".\Releases\CProcessingTemplate\" /s /y /q
		)
		REM the example programs, as source to read and copy from
		XCOPY ".\examples\*" ".\Releases\CProcessingTemplate\examples\" /s /y /q
		REM the zip holds one folder, CProcessingTemplate, as the Linux and macOS packages do
		REM ZipFile, not Compress-Archive: Windows PowerShell's Compress-Archive
		REM opens each file unshared, so a virus scan of a file just copied makes
		REM it leave that file out of the zip with only a warning
		powershell -NoProfile -Command "$ErrorActionPreference = 'Stop'; Add-Type -AssemblyName System.IO.Compression.FileSystem; [IO.Compression.ZipFile]::CreateFromDirectory(\"$PWD\Releases\CProcessingTemplate\", \"$PWD\Releases\CProcessingTemplate.zip\", 'Optimal', $true)" || (
			ECHO **  Writing the zip failed  **
			GOTO :fail
		)

		REM cleanup uncompressed folder
		RMDIR .\Releases\CProcessingTemplate\ /s /q
	)

:end
    EXIT /B 0

REM a failure jumps here: the exit code is set at the top level, outside any
REM block or CALL, so it reaches whatever ran the script, cmd /c included
:fail
    EXIT /B 1

:require_libs
	REM %1 is the folder holding lib\x64 and lib\x86: the template builds all
	REM four configurations, so it needs the Debug and Release DLL and import
	REM library for both platforms
	SET "CP_Script_Missing="
	FOR %%a in (x64 x86) do (
		FOR %%f in (CProcessing.dll CProcessing.lib CProcessingd.dll CProcessingd.lib) do (
			IF NOT EXIST "%~1\lib\%%a\%%f" (
				ECHO **  Missing %~1\lib\%%a\%%f  **
				SET "CP_Script_Missing=yes"
			)
		)
	)
	IF DEFINED CP_Script_Missing (
		ECHO **  Build the library in all four configurations first: add -r all, from a Developer Command Prompt  **
		EXIT /B 1
	)
	EXIT /B 0
