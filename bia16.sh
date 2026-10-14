#CFLAGS="-march=i8088 -mcmodel=small -li86 -mnewlib-nano-stdio -Os -fomit-frame-pointer -mregparmcall -flto -fwhole-program -Wall -Wextra"
#CFLAGS="-march=i8088 -mcmodel=small -li86 -mnewlib-nano-stdio -Os -fomit-frame-pointer -mregparmcall                       -Wall -Wextra"
CFLAGS="-march=i8088 -mcmodel=small -li86 -mnewlib-nano-stdio -Os -fomit-frame-pointer -mregparmcall"

GLOBOBJS=""
GLOBOBJS+=" tinfck1.c"
GLOBOBJS+=" keenmain.c"
GLOBOBJS+=" keen1act.c"
GLOBOBJS+=" idlibc.c"
GLOBOBJS+=" keendemo.c"
GLOBOBJS+=" keenscrn.c"
GLOBOBJS+=" idasm.c"
GLOBOBJS+=" endscrn.c"
GLOBOBJS+=" gccia16.c"

ia16-elf-gcc $GLOBOBJS $CFLAGS -o rck1/rck1ia.exe
