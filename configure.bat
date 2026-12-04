@echo off
REM Modified from LiveCode Community. This copy, OpenXTalk-Beyond's
REM (https://github.com/SethMorrowSoftware/OpenXTalk-Beyond), has changes by
REM Seth Morrow (2026); its Git history and CHANGELOG.md say what changed.

REM Configures the Windows build
REM
REM Optional environment variables:
REM   PYTHON       The python.exe to run config.py with, a Python 3.8 or
REM                later. The default is python on the PATH
REM   TARGET_ARCH  x64 or x86_64 (the default), or x86 or i386
REM   NOPAUSE, CI  If either is set, never wait for a key press

SETLOCAL EnableExtensions

REM Set this variable if any warnings have been reported
SET warnings=0

REM Not all versions of windows the the %programfiles(x86)% variable
IF NOT DEFINED programfiles(x86) SET programfiles(x86)=%programfiles%

REM When calling configure.bat from the command line, BUILD_EDITION is not defined
IF NOT DEFINED BUILD_EDITION SET BUILD_EDITION=community

REM Target architecture currently defaults to 64-bit x86_64
IF NOT DEFINED TARGET_ARCH SET TARGET_ARCH=x64

REM Make sure TARGET_ARCH is always x86 or x86_64

IF %TARGET_ARCH%==x64 (
  SET TARGET_ARCH=x86_64
) ELSE IF %TARGET_ARCH%==i386 (
  SET TARGET_ARCH=x86
) ELSE IF %TARGET_ARCH% ==x86 (
  REM Valid
) ELSE IF %TARGET_ARCH% == x86_64 (
  REM Valid
) ELSE (
  ECHO >&2 Error: invalid target arch %TARGET_ARCH%
  EXIT /B 1
)

REM Locate a Python 3.8 or later, which config.py and gyp need: PYTHON if it
REM is set, else python on the PATH. (They ran on Python 2.7 until gyp moved
REM to Python 3; a C:\Python27 left from then is no longer used.)
IF DEFINED PYTHON SET "PYTHON=%PYTHON:"=%"
IF NOT DEFINED PYTHON (
  WHERE /Q python 1>NUL 2>NUL
  IF ERRORLEVEL 1 (
    ECHO >&2 Error: could not locate a copy of python. Install Python 3 from python.org or set PYTHON to its python.exe
    CALL :pause
    EXIT /B 1
  )
  SET PYTHON=python
)

"%PYTHON%" -c "import sys; sys.exit(0 if sys.version_info >= (3, 8) else 1)" 1>NUL 2>NUL
IF NOT ERRORLEVEL 1 GOTO python_ok
ECHO >&2 Error: config.py and gyp need Python 3.8 or later, but "%PYTHON%" is older or could not be run. Install Python 3 from python.org or set PYTHON to its python.exe
CALL :pause
EXIT /B 1

:python_ok
REM Show which Python will be used
"%PYTHON%" -c "import sys, platform; print('Using Python ' + platform.python_version() + ' from ' + sys.executable)"
IF ERRORLEVEL 1 (
  ECHO >&2 Error: could not run "%PYTHON%"
  CALL :pause
  EXIT /B 1
)

REM The Microsoft Speech SDK 5.1 is not needed: revSpeech uses sapi.h from the
REM Windows SDK.

REM Pause so any warnings can be seen
IF %warnings% NEQ 0 CALL :pause

REM Run the configure step
"%PYTHON%" config.py --platform win-%TARGET_ARCH% %extra_options% %gypfile%
SET result=%ERRORLEVEL%

REM Pause so that the user gets a chance to see the output, including any error
IF %result% NEQ 0 ECHO >&2 Error: config.py failed with exit code %result%
CALL :pause
EXIT /B %result%

REM Wait for a key press, unless NOPAUSE or CI is set (unattended builds)
:pause
IF DEFINED NOPAUSE GOTO :EOF
IF DEFINED CI GOTO :EOF
PAUSE
GOTO :EOF
