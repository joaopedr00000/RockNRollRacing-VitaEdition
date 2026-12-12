/* Run the exact same checked patch code as the private Vita AOT build. */
#include <stdio.h>
#include <stdlib.h>
#include "rnrr_rompatch.h"
int main(int argc,char **argv){
 if(argc!=3)return 2;
 const size_t n=1048576;
 unsigned char *b=malloc(n);if(!b)return 1;
 FILE *f=fopen(argv[1],"rb");if(!f){free(b);return 1;}
 size_t got=fread(b,1,n,f);int extra=fgetc(f);fclose(f);
 if(got!=n||extra!=EOF||!RnrrRomPatchApplyFps30(b,n)||!RnrrRomPatchApply(b,n)){free(b);return 1;}
 f=fopen(argv[2],"wb");if(!f){free(b);return 1;}
 int ok=fwrite(b,1,n,f)==n; if(fclose(f))ok=0;free(b);return ok?0:1;
}
