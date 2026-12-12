#include "scale2x.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 uint32_t one=0xff112233,out[36]={0};
 rnrr_scale2x(&one,1,1,out);
 for(int i=0;i<4;i++)assert(out[i]==one);
 const uint32_t src[9]={0,1,0,1,2,3,0,4,0};
 rnrr_scale2x(src,3,3,out);
 assert(out[2*6+2]==1);assert(out[2*6+3]==2);
 assert(out[3*6+2]==2);assert(out[3*6+3]==2);
 const uint32_t flat[4]={9,9,9,9};
 rnrr_scale2x(flat,2,2,out);
 for(int i=0;i<16;i++)assert(out[i]==9);
 puts("Scale2x tests passed");
 return 0;
}
