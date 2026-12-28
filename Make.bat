@rem C² on Windows:  make.bat [release] [clang] [cl flags...]   (the order doesn't matter)
@rem   make.bat               debug build:     /DNDEBUG /Zi (no optimization, symbols in c2.pdb)
@rem   make.bat release       optimized build: /DNDEBUG /Zi /MT /O2
@rem   make.bat clang         the same with clang-cl;  make.bat clang release, or release clang
@rem   make.bat test [SUITE]  make.bat bench [NAME]  make.bat example  make.bat tour  make.bat tidy (or: clean)
@rem It works from any folder.  Without "release", c2 itself runs several times slower: use release to measure or ship.
@rem (MIR needs NDEBUG either way: one of its internal checks fails on valid code.)
@rem (test, bench: the rest of the line as typed: %2 %3... would split --modes api,text at its commas)
@if not exist c2.h if exist "%~dp0c2.h" goto :there
@if "%1"=="test"  for /f "tokens=1,*" %%a in ("%*") do tests\test.bat %%b
@if "%1"=="bench" for /f "tokens=1,*" %%a in ("%*") do tests\cbench.bat %%b
@if "%1"=="clean" call "%~f0" tidy & exit /b
@if "%1"=="tidy"  rd /q /s .build .build-clang 2> nul
@if "%1"=="tidy"  del *.exe *.obj *.pdb *.ilk 2> nul & exit /b
@if "%1"=="example" call "%~f0" example.c && example & exit /b
@if "%1"=="tour"  goto :tour

@rem Detect platform target (x86, x64 or arm64). We'll use the Developer Prompt's if we're in one, else this machine's
@set ARCH=%VSCMD_ARG_TGT_ARCH%
@if "%ARCH%"=="" set ARCH=%PROCESSOR_ARCHITECTURE%
@if defined PROCESSOR_ARCHITEW6432 if "%VSCMD_ARG_TGT_ARCH%"=="" set ARCH=%PROCESSOR_ARCHITEW6432%
@if /i "%ARCH%"=="AMD64" set ARCH=x64
@if /i "%ARCH%"=="ARM64" set ARCH=arm64
@if /i "%ARCH%"=="x86" echo C2 needs a 64-bit target: open the x64 Native Tools Command Prompt & exit /b 1
@rem Find Visual Studio (via vswhere, which is shipped with it) and set it up for that target
@where cl >nul 2>nul || (
  for /f "usebackq delims=" %%v in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -prerelease -property installationPath`) do @call "%%v\VC\Auxiliary\Build\vcvarsall.bat" %ARCH% >nul
  @where cl >nul 2>nul || (echo no Visual Studio C++ tools found & pause & exit /b 1)
)

@setlocal
@set "ARGS= %* "
@set "CC=cl /nologo /MP /FS"
@set "FLAGS=/DNDEBUG"
@if not "%ARGS: release =%"=="%ARGS%" set "FLAGS=/DNDEBUG /MT /O2" & set "ARGS=%ARGS: release = %"
@if not "%ARGS: clang =%"=="%ARGS%" set "CC=clang-cl /nologo /D_CRT_SECURE_NO_WARNINGS" & set "ARGS=%ARGS: clang = %"
@set "SRC=c2.c"
@set "RPM=c2-rpmalloc.obj"
@set "DEFS=/DC2_RPMALLOC"
@if not "%ARGS: example.c =%"=="%ARGS%" set "SRC=" & set "RPM=" & set "DEFS="
@rem (rpmalloc: always optimized, as in the Makefile)
@if not defined RPM goto :build
%CC% /DNDEBUG /O2 /Zi /c 3rd\c2-rpmalloc.c /Fo%RPM%
@if errorlevel 1 exit /b 1
:build
%CC% %FLAGS% %DEFS% /Zi %ARGS% %SRC% 3rd\mir.c 3rd\mir-gen.c %RPM% /link /STACK:8388608
@exit /b %errorlevel%

@rem make.bat tour: every demo in tour\ shown and run, in order; N(ext), B(ack), Q(uit)
:tour
@if not exist c2.exe (echo %~dp0c2.exe not found: build it first ^(make^) & exit /b 1)
@setlocal enabledelayedexpansion
@set n=0
@for %%i in (tour\??_*) do @(set /a n+=1 >nul & set "f!n!=%%i")
@set i=1
:tour_next
@if !i! gtr !n! exit /b 0
@for %%k in (!i!) do @set "f=!f%%k!"
@cls
@echo // !f! (!i!/!n!)
@echo // ---
@type "!f!"
@echo.
@c2 "!f!"
@echo.
@choice /c nbq /n /m "[B]ack, [N]ext, [Q]uit: "
@if errorlevel 3 exit /b 0
@if errorlevel 2 (if !i! gtr 1 set /a i-=1 >nul) & goto :tour_next
@set /a i+=1 >nul
@goto :tour_next

@rem run from another folder: there and back
:there
@pushd "%~dp0"
@call "%~f0" %*
@popd
@exit /b %errorlevel%
