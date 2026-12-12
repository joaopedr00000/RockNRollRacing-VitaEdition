/* Hardware diagnostic only. No game core or copyrighted assets. */
#include <psp2/ctrl.h>
#include <psp2/display.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/processmgr.h>
#include <stdint.h>
#include <string.h>
#include "input.h"

enum { WIDTH=960, HEIGHT=544, PITCH=960, BLOCK=256*1024,
       SIZE=((PITCH*HEIGHT*4+BLOCK-1)/BLOCK)*BLOCK };
static uint16_t convert(const SceCtrlData *p)
{
    const uint32_t sdk[]={SCE_CTRL_CROSS,SCE_CTRL_SQUARE,SCE_CTRL_SELECT,SCE_CTRL_START,
      SCE_CTRL_UP,SCE_CTRL_DOWN,SCE_CTRL_LEFT,SCE_CTRL_RIGHT,SCE_CTRL_CIRCLE,
      SCE_CTRL_TRIANGLE,SCE_CTRL_LTRIGGER,SCE_CTRL_RTRIGGER};
    uint16_t mask=0;
    for(unsigned i=0;i<12;i++) if(p->buttons & sdk[i]) mask|=(uint16_t)(1u<<i);
    return rnrr_pad_mask(mask,p->lx,p->ly);
}
static void paint(uint32_t *pixels,uint16_t pad)
{
    const uint32_t colors[]={0xff222222,0xff0000ff,0xff00ff00,0xffff0000,
        0xff00ffff,0xffff00ff,0xffffff00,0xffffffff};
    for(unsigned y=0;y<HEIGHT;y++) for(unsigned x=0;x<WIDTH;x++)
        pixels[y*PITCH+x]=colors[x*8/WIDTH];
    for(unsigned b=0;b<12;b++) {
        unsigned x0=12+b*79;
        uint32_t c=(pad&(1u<<b))?0xff00ff00:0xff303030;
        for(unsigned y=220;y<324;y++) for(unsigned x=x0;x<x0+64;x++) pixels[y*PITCH+x]=c;
    }
}
int main(void)
{
    SceUID ids[2]={-1,-1};
    uint32_t *pixels[2]={0,0};
    int result=1;
    for(unsigned i=0;i<2;i++) {
        ids[i]=sceKernelAllocMemBlock("rnrr-lab",SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW,SIZE,NULL);
        void *base=NULL;
        if(ids[i]<0 || sceKernelGetMemBlockBase(ids[i],&base)<0 || !base) goto done;
        pixels[i]=base;
    }
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
    unsigned back=0;
    for(;;) {
        SceCtrlData p;
        memset(&p,0,sizeof(p)); p.lx=p.ly=128;
        if(sceCtrlPeekBufferPositive(0,&p,1)<0) goto done;
        uint16_t pad=convert(&p);
        if((pad&(RNRR_START|RNRR_SELECT))==(RNRR_START|RNRR_SELECT)) { result=0; break; }
        paint(pixels[back],pad);
        SceDisplayFrameBuf fb={0};
        fb.size=sizeof(fb); fb.base=pixels[back]; fb.pitch=PITCH;
        fb.pixelformat=SCE_DISPLAY_PIXELFORMAT_A8B8G8R8; fb.width=WIDTH; fb.height=HEIGHT;
        if(sceDisplaySetFrameBuf(&fb,SCE_DISPLAY_SETBUF_NEXTFRAME)<0) goto done;
        if(sceDisplayWaitVblankStart()<0) goto done;
        back^=1;
    }
done:
    /* Process teardown reclaims display memory; do not free a scanned-out buffer. */
    sceKernelExitProcess(result);
    return result;
}
