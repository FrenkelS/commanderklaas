cd rck1
rm rck1ia.exe
cd ..

#CFLAGS="-march=i8088 -mcmodel=small -li86 -mnewlib-nano-stdio -Os -fomit-frame-pointer -mregparmcall -flto -fwhole-program -Wall -Wextra"
CFLAGS="-march=i8088 -mcmodel=small -li86 -mnewlib-nano-stdio -Os -fomit-frame-pointer -mregparmcall                       -Wall -Wextra"

GLOBOBJS=""
GLOBOBJS+=" tinfck1.c"
GLOBOBJS+=" keenmain.c"
GLOBOBJS+=" keen1act.c"
GLOBOBJS+=" idlibc.c"
GLOBOBJS+=" keendemo.c"
GLOBOBJS+=" keenscrn.c"
GLOBOBJS+=" i_ibm.c"
GLOBOBJS+=" i_ibmve.c"
GLOBOBJS+=" endscrn.c"
GLOBOBJS+=" cgccia16.c"

ia16-elf-gcc $GLOBOBJS $CFLAGS -o rck1/rck1ia.exe
