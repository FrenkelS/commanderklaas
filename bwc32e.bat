cd rck1
del rck1w32e.exe
del rck1w32e.map
cd ..

set CFLAGS=-3r -os -bcl=dos4g -mf -q -wx

@set GLOBOBJS=
@set GLOBOBJS=%GLOBOBJS% tinfck1.c
@set GLOBOBJS=%GLOBOBJS% keenmain.c
@set GLOBOBJS=%GLOBOBJS% keen1act.c
@set GLOBOBJS=%GLOBOBJS% idlib.c
@set GLOBOBJS=%GLOBOBJS% keendemo.c
@set GLOBOBJS=%GLOBOBJS% keenscrn.c
@set GLOBOBJS=%GLOBOBJS% i_ibm.c
@set GLOBOBJS=%GLOBOBJS% i_ibmve.c
@set GLOBOBJS=%GLOBOBJS% endscrn.c
@set GLOBOBJS=%GLOBOBJS% cwatcomc.c

wcl386 %GLOBOBJS% %CFLAGS% -fe=rck1/rck1w32e.exe -fm=rck1/rck1w32e.map

del *.err
del *.obj
