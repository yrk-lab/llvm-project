/* frame.c's other half, built by Plan 9's compiler: uses every register it may */
#include <u.h>
#include <libc.h>
int clobber(int a, ...){
	register uvlong x9=a,x10=a+1,x11=a+2,x12=a+3,x13=a+4,x14=a+5,x15=a+6,x16=a+7,x17=a+8,x18=a+9; double f[8], g=a, h=a+1, i=a+2; int k;
	for(k=0;k<3;k++){ x9+=x10;x10^=x11;x11+=x12;x12^=x13;x13+=x14;x14^=x15;x15+=x16;x16^=x17;x17+=x18;x18^=x9; g+=h;h*=i;i-=g; f[k]=g; }
	return x9^x10^x11^x12^x13^x14^x15^x16^x17^x18^(int)f[1];
}
int fill(char *p, int n, int c){ memset(p, c, n); clobber(c, n); return n; }
void jump(void *e, int v){ char b[300]; memset(b, 0x55, sizeof b); clobber(b[3]); longjmp(e, v); }
