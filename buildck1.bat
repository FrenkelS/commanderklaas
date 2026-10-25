cd rck1
del *.obj
del rck1.exe
cd ..

tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c tinfck1.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keenmain.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keen1act.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c idlibc.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keendemo.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keenscrn.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c i_ibmve.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c endscrn.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c cturboc.c

tasm /MX /ZI /O IDASM.ASM,RCK1\IDASM.OBJ

cd rck1
@rem tlink /c X:\LIB\c0s.obj tinfck1.obj keenmain.obj keen1act.obj idlibc.obj keendemo.obj keenscrn.obj i_ibmve.obj idasm.obj endscrn.obj cturboc.obj, rck1,, X:\LIB\cs.lib

rename tinfck1.obj t.obj
rename keenmain.obj km.obj
rename keen1act.obj k1a.obj
rename idlibc.obj ic.obj
rename keendemo.obj kd.obj
rename keenscrn.obj ks.obj
rename i_ibmve.obj ie.obj
rename idasm.obj ia.obj
rename endscrn.obj es.obj
rename cturboc.obj tc.obj
tlink X:\LIB\c0s.obj t.obj km.obj k1a.obj ic.obj kd.obj ks.obj ie.obj ia.obj es.obj tc.obj, rck1,, X:\LIB\cs.lib
cd ..
