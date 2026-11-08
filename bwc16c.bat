cd rck1
del rck1w16c.exe
del rck1w16c.map
cd ..

set CFLAGS=-0 -os -bcl=dos -ms -q -wx

@set GLOBOBJS=
@set GLOBOBJS=%GLOBOBJS% tinfck1.c
@set GLOBOBJS=%GLOBOBJS% keenmain.c
@set GLOBOBJS=%GLOBOBJS% keen1act.c
@set GLOBOBJS=%GLOBOBJS% idlib.c
@set GLOBOBJS=%GLOBOBJS% keendemo.c
@set GLOBOBJS=%GLOBOBJS% keenscrn.c
@set GLOBOBJS=%GLOBOBJS% i_ibm.c
@set GLOBOBJS=%GLOBOBJS% i_ibmvc.c
@set GLOBOBJS=%GLOBOBJS% endscrn.c
@set GLOBOBJS=%GLOBOBJS% cwatcomc.c

wcl %GLOBOBJS% %CFLAGS% -fe=rck1/rck1w16c.exe -fm=rck1/rck1w16c.map

del *.err
del *.obj
