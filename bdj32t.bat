if "%DJDIR%" == "" goto error

set CFLAGS=-march=i386
@rem set CFLAGS=%CFLAGS% -g
@rem set CFLAGS=%CFLAGS% -Ofast -flto -fwhole-program -fomit-frame-pointer -funroll-loops -fgcse-sm -fgcse-las -fipa-pta -mpreferred-stack-boundary=2 -Wno-attributes -Wpedantic
set CFLAGS=%CFLAGS% -O0 -flto -fwhole-program -fomit-frame-pointer -funroll-loops -fgcse-sm -fgcse-las -fipa-pta -mpreferred-stack-boundary=2 -Wno-attributes -Wpedantic
@rem set CFLAGS=%CFLAGS% -Wall -Wextra

@set GLOBOBJS=
@set GLOBOBJS=%GLOBOBJS% tinfck1.c
@set GLOBOBJS=%GLOBOBJS% keenmain.c
@set GLOBOBJS=%GLOBOBJS% keen1act.c
@set GLOBOBJS=%GLOBOBJS% idlib.c
@set GLOBOBJS=%GLOBOBJS% keendemo.c
@set GLOBOBJS=%GLOBOBJS% keenscrn.c
@set GLOBOBJS=%GLOBOBJS% i_ibm.c
@set GLOBOBJS=%GLOBOBJS% i_ibmvt.c
@set GLOBOBJS=%GLOBOBJS% endscrn.c
@set GLOBOBJS=%GLOBOBJS% cgcc.c

gcc %GLOBOBJS% %CFLAGS% -o rck1/RCK1DJT.EXE
strip -s rck1/RCK1DJT.EXE
stubedit rck1/RCK1DJT.EXE dpmi=CWSDPR0.EXE

goto end

:error
@echo Set the environment variables before running this script!

:end
