#include "filter.h"
__declspec(dllimport) void ExitProcess(unsigned);
enum { W=480, H=320 };
static Pixel src[W*H], dst[W*H];

static void mark(int x, int y, int scale) {
    for (int j=0; j<7*scale; ++j)
        for (int i=0; i<7*scale; ++i) {
            int u=i/scale, v=j/scale;
            if (!u || !v || u==6 || v==6 || (u>=2 && u<=4 && v>=2 && v<=4))
                src[(y+j)*W+x+i]=0xffffff;
        }
}

void start(void) {
    if (filter(src,dst,W,H)) ExitProcess(1);
    for (int s=3; s<=10; ++s) {
        for (int i=0;i<W*H;i++) src[i]=0x1d1e29;
        mark(20,20,s);
        mark(20+14*s,20,s);
        if (filter(src,dst,W,H)&1) ExitProcess(2);
        mark(20,20+14*s,s);
        if (filter(src,dst,W,H)!=1) ExitProcess(3);
        for (int j=20;j<20+21*s;j++)
            for (int i=20;i<20+21*s;i++) {
                int k=j*W+i;
                if (dst[k]!=(src[k]==0xffffff ? 0xff000000 : 0xffffffff)) ExitProcess(4);
            }
        if (dst[0] || dst[20*W+19]!=0xffffffff) ExitProcess(5);
    }
    for (int i=0;i<W*H;i++) src[i]=i%W>150 ? 0x81848d : 0;
    src[100*W+200]=0;
    if (filter(src,dst,W,H)!=2 || dst[100*W+200] || !dst[200*W+300]) ExitProcess(6);
    for (int i=0;i<W*H;i++) src[i]=0;
    for (int j=10;j<40;j++) for(int i=40;i<70;i++) src[j*W+i]=0xffffff;
    src[25*W+55]=0xffcc00;
    if (filter(src,dst,W,H)!=4 || dst[25*W+55] || !dst[10*W+40]) ExitProcess(7);
    ExitProcess(0);
}
