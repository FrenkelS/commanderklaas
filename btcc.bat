cd rck1
del *.obj
del rck1tcc.exe
cd ..

tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c tinfck1.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keenmain.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keen1act.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c idlib.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keendemo.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c keenscrn.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c i_ibm.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c i_ibmvc.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c endscrn.c
tcc -a -v -G -O -Z -nRCK1 -IX:\INCLUDE -c cturboc.c

cd rck1
@rem tlink /c X:\LIB\c0s.obj tinfck1.obj keenmain.obj keen1act.obj idlib.obj keendemo.obj keenscrn.obj i_ibm.obj i_ibmvc.obj endscrn.obj cturboc.obj, rck1tcc,, X:\LIB\cs.lib

rename tinfck1.obj t.obj
rename keenmain.obj km.obj
rename keen1act.obj k1a.obj
rename idlib.obj ic.obj
rename keendemo.obj kd.obj
rename keenscrn.obj ks.obj
rename i_ibm.obj ibm.obj
rename i_ibmvc.obj iv.obj
rename endscrn.obj es.obj
rename cturboc.obj tc.obj
tlink X:\LIB\c0s.obj t.obj km.obj k1a.obj ic.obj kd.obj ks.obj ibm.obj iv.obj es.obj tc.obj, rck1tcc,, X:\LIB\cs.lib
cd ..
