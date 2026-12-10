cd rck1
rm rck1ast.tos
cd ..

CFLAGS="-march=68000 -Ofast -fomit-frame-pointer -mfastcall -flto -fwhole-program -Wall -Wextra"

GLOBOBJS=""
GLOBOBJS+=" tinfck1.c"
GLOBOBJS+=" keenmain.c"
GLOBOBJS+=" keen1act.c"
GLOBOBJS+=" idlib.c"
GLOBOBJS+=" keendemo.c"
GLOBOBJS+=" keenscrn.c"
GLOBOBJS+=" i_ast.c"
GLOBOBJS+=" i_astv.c"
GLOBOBJS+=" endscrn.c"
GLOBOBJS+=" cgcc.c"

#m68k-atari-mintelf-gcc $GLOBOBJS $CFLAGS -o rck1/rck1ast.tos -s
m68k-atari-mintelf-gcc -nostdlib libcmini/crt0.o $GLOBOBJS $CFLAGS -o rck1/rck1ast.tos -s -Llibcmini -lcmini -lgcc
