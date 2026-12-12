#include "scale2x.h"
#include <stddef.h>
/* Scale2x edge-directed pixel art magnification. Preserves source colors
 * rather than inventing intermediate colors or altering guest geometry. */
void rnrr_scale2x(const uint32_t *src,int w,int h,uint32_t *dst)
{
    if(!src||!dst||w<=0||h<=0)return;
    const size_t pitch=(size_t)w*2;
    for(int y=0;y<h;y++){
        const uint32_t *row=src+(size_t)y*w;
        const uint32_t *up=y?row-w:row;
        const uint32_t *dn=y+1<h?row+w:row;
        uint32_t *a=dst+(size_t)y*2*pitch,*b=a+pitch;
        for(int x=0;x<w;x++){
            uint32_t B=up[x],D=row[x?x-1:x],E=row[x],F=row[x+1<w?x+1:x],H=dn[x];
            if(B!=H && D!=F){
                a[2*x]=D==B?D:E; a[2*x+1]=B==F?F:E;
                b[2*x]=D==H?D:E; b[2*x+1]=H==F?F:E;
            }else a[2*x]=a[2*x+1]=b[2*x]=b[2*x+1]=E;
        }
    }
}
