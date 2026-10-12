#include "idlib.h"

void outport(int __portid, int __value) {}
void outportb(int __portid, unsigned char __value) {}
void gotoxy (int __x, int __y) {}
unsigned char inportb(int __portid) {return 0;}
void far *farmalloc(unsigned long __nbytes) {return NULL;}
void farfree(void far *__block) {}
void pokeb(unsigned ___segment, unsigned __offset, char __value) {}
void harderr(int (*handler)()) {}
void hardresume(int __axret) {}
