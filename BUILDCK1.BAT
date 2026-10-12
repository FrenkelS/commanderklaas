@rem del *.obj
@rem del rck1.exe

tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c tinfck1.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keenmain.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keen1act.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c idlibc.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keendemo.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keenscrn.c

tasm /MX /ZI /O IDASM.ASM,RCK1\IDASM.OBJ

cd rck1
@rem tlink /c X:\LIB\c0s.obj tinfck1.obj keenmain.obj keen1act.obj idlibc.obj keendemo.obj keenscrn.obj idasm.obj endscrn.obj, rck1,, X:\LIB\cs.lib
@rem tlink X:\LIB\c0s.obj t.obj km.obj k1a.obj ic.obj kd.obj ks.obj ia.obj es.obj, rck1,, X:\LIB\cs.lib
cd ..

@rem del *.obj
