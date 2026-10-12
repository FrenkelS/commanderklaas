@rem del *.obj
@rem del rck1.exe

tcc -a -f- -v -G -O -Z -vi- -weas -nRCK1 -IX:\INCLUDE -P-.C -c tinfck1.c
tcc -a -f- -v -G -O -Z -vi- -weas -nRCK1 -IX:\INCLUDE -P-.C -c keenmain.c
tcc -a -f- -v -G -O -Z -vi- -weas -nRCK1 -IX:\INCLUDE -P-.C -c keen1act.c
tcc -a -f- -v -G -O -Z -vi- -weas -nRCK1 -IX:\INCLUDE -P-.C -c idlibc.c
tcc -a -f- -v -G -O -Z -vi- -weas -nRCK1 -IX:\INCLUDE -P-.C -c keendemo.c
tcc -a -f- -v -G -O -Z -vi- -weas -nRCK1 -IX:\INCLUDE -P-.C -c keenscrn.c

tasm /MX /ZI /O IDASM.ASM,RCK1\IDASM.OBJ

cd rck1
@rem tlink /c X:\LIB\c0s.obj tinfck1.obj keenmain.obj keen1act.obj idlibc.obj keendemo.obj keenscrn.obj idasm.obj endscrn.obj, rck1,, X:\LIB\cs.lib
tlink X:\LIB\c0s.obj t.obj km.obj k1a.obj ic.obj kd.obj ks.obj ia.obj es.obj, rck1,, X:\LIB\cs.lib
cd ..

@rem del *.obj
