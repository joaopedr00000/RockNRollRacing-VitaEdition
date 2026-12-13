/* Native Vita host for the actual Rock N' Roll Racing runtime.
 * No ROM or music assets are embedded. */
#include <SDL.h>
#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common_cpu_infra.h"
#include "common_rtl.h"
#include "cpu_state.h"
#include "snes/snes.h"
#include "snes/ppu.h"
#include "snes/interp_bridge.h"
#include "snes/msu1.h"
#include "sha256.h"
#include "desktop/config.h"
#include "game_rtl.h"
#include "beam_frame_driver.h"
#include "rnrr_display.h"
#include "rnrr_rompatch.h"
#include "rnrr_msu.h"
#include "input.h"
#include "scale2x.h"

#define ROOT "ux0:data/RockNRollRacing"
#define ROM ROOT "/game.sfc"
#define SAVE ROOT "/saves/quick.sav"
#define TMP_SAVE ROOT "/saves/quick.tmp"
#define LOG ROOT "/port.log"
#define MUSIC ROOT "/music"
enum { WIDTH=960, HEIGHT=544, MAXW=RNRR_MAX_FRAME_WIDTH, H=224, ROM_SIZE=1048576 };
static uint32_t field[MAXW*H], frame[MAXW*H];
static SDL_mutex *apu_mutex;
static FILE *logfile;
static int frame_w=256, frame_h=H;
static int patch30=0;
static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static int texw, texh;
/* 0: classic direct, 1: wide GPU scaling, 2: wide Scale2x, 3: B003 interpolation. */
static int profile=0;
static const char *const profile_names[]={"FAST_4_3_GPU","WIDE_GPU","WIDE_SCALE2X","B003_INTERPOLATION"};
static const uint32_t *present_pixels=field;
static uint64_t perf_sum[5],perf_peak;
static unsigned perf_count;
static uint64_t perf_start;
static void perf_reset(void){
  memset(perf_sum,0,sizeof(perf_sum));perf_peak=0;perf_count=0;
  perf_start=SDL_GetPerformanceCounter();
}
static void apply_profile(void){
  RnrrOnReset();
  RnrrDisplaySetWidescreen(profile?RNRR_WS_16_9:RNRR_WS_OFF);
  RnrrDisplaySetPresentationFps(profile==3,60);
  perf_reset();
}
static uint32_t scaled[MAXW*H*4];
bool g_new_ppu=true, g_ws_active=false;
int g_ws_extra=0;
struct SpcPlayer *g_spc_player=NULL;
Config g_config={0};
void MkDir(const char *path){ sceIoMkdir(path,0777); }
void ChangeWindowScale(int n){ (void)n; } /* fixed physical display */
void RtlApuLock(void){ if(apu_mutex) SDL_LockMutex(apu_mutex); }
void RtlApuUnlock(void){ if(apu_mutex) SDL_UnlockMutex(apu_mutex); }
void RtlDrawPpuFrame(uint8 *dst,size_t pitch,uint32 flags){
  (void)flags;
  if(dst) for(int y=0;y<frame_h;y++) memcpy(dst+(size_t)y*pitch,present_pixels+(size_t)y*frame_w,(size_t)frame_w*4);
}
static void note(const char *s){ if(logfile){fprintf(logfile,"%s\n",s);fflush(logfile);} }
void Die(const char *s){ note(s); fprintf(stderr,"%s\n",s); exit(1); }
int RnrrModsWidescreenMode(void){return profile?RNRR_WS_16_9:RNRR_WS_OFF;}
int RnrrModsFps30Enabled(void){return patch30;}
static void audio_cb(void *ud,Uint8 *stream,int len){
  (void)ud; memset(stream,0,(size_t)len);
  RtlRenderAudio((int16 *)stream,len/4,2);
}
static uint16_t pad_read(void){
  SceCtrlData p={0}; p.lx=p.ly=128;
  if(sceCtrlPeekBufferPositive(0,&p,1)<0) return 0;
  const uint32_t key[]={SCE_CTRL_CROSS,SCE_CTRL_SQUARE,SCE_CTRL_SELECT,SCE_CTRL_START,
    SCE_CTRL_UP,SCE_CTRL_DOWN,SCE_CTRL_LEFT,SCE_CTRL_RIGHT,SCE_CTRL_CIRCLE,SCE_CTRL_TRIANGLE,
    SCE_CTRL_LTRIGGER,SCE_CTRL_RTRIGGER};
  uint16_t mask=0;
  for(unsigned i=0;i<12;i++) if(p.buttons&key[i]) mask|=(uint16_t)(1u<<i);
  return rnrr_pad_mask(mask,p.lx,p.ly);
}
static uint8_t *load_rom(void){
  const char *paths[]={"app0:game.sfc",ROM,ROOT "/Rock N' Roll Racing (USA).sfc",ROOT "/Rock N' Roll Racing (U).smc"};
  FILE *f=NULL;
  for(unsigned i=0;i<sizeof(paths)/sizeof(paths[0]);i++) if((f=fopen(paths[i],"rb"))) break;
  if(!f){note("Missing ROM in package or data folder: " ROM);return NULL;}
  if(fseek(f,0,SEEK_END)){fclose(f);return NULL;}
  long n=ftell(f);
  if(n!=ROM_SIZE && n!=ROM_SIZE+512){fclose(f);note("Wrong ROM size");return NULL;}
  if(fseek(f,n-ROM_SIZE,SEEK_SET)){fclose(f);return NULL;}
  uint8_t *rom=malloc(ROM_SIZE);
  if(!rom||fread(rom,1,ROM_SIZE,f)!=ROM_SIZE){free(rom);fclose(f);return NULL;}
  fclose(f);
  uint8_t digest[32];char hex[65];sha256_compute(rom,ROM_SIZE,digest);
  for(unsigned i=0;i<32;i++) snprintf(hex+i*2,3,"%02x",digest[i]);
  if(strcmp(hex,"9d721753301278325c851f1843d669a697aed757dcf6495a31fc31ddf664b182")){
    note("Unsupported ROM SHA256 (headerless)");free(rom);return NULL;
  }
  note("Verified USA ROM payload");
  return rom;
}
static void present(void){
  const uint64_t t0=SDL_GetPerformanceCounter();
  const int factor=profile>=2?2:1;
  const int tw=frame_w*factor, th=frame_h*factor;
  if(!texture||texw!=tw||texh!=th){
    if(texture)SDL_DestroyTexture(texture);
    texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,tw,th);
    texw=tw; texh=th;
    if(!texture)Die(SDL_GetError());
    SDL_SetTextureScaleMode(texture,SDL_ScaleModeLinear);
  }
  const uint32_t *pixels=present_pixels;
  if(factor==2){rnrr_scale2x(present_pixels,frame_w,frame_h,scaled);pixels=scaled;}
  const uint64_t t1=SDL_GetPerformanceCounter();
  if(SDL_UpdateTexture(texture,NULL,pixels,tw*4)<0)Die(SDL_GetError());
  const uint64_t t2=SDL_GetPerformanceCounter();
  SDL_SetRenderDrawColor(renderer,0,0,0,255);
  SDL_RenderClear(renderer);
  SDL_Rect rect={0,0,WIDTH,HEIGHT};
  if(frame_w==256){rect.w=HEIGHT*4/3;rect.x=(WIDTH-rect.w)/2;}
  SDL_RenderCopy(renderer,texture,NULL,&rect);
  SDL_RenderPresent(renderer);
  perf_sum[2]+=t1-t0;perf_sum[3]+=t2-t1;
  perf_sum[4]+=SDL_GetPerformanceCounter()-t2;
}
static int save_state(void){
  if(!RtlSaveSnapshot(TMP_SAVE))return 0;
  if(rename(TMP_SAVE,SAVE)==0)return 1;
  /* Keep the previous save intact if the filesystem cannot replace it. */
  remove(TMP_SAVE);return 0;
}
static void error_screen(const char *why){
  note(why);
  SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Rock N Roll Racing Vita",why,window);
}
int main(int argc,char **argv){
  (void)argc;(void)argv;
  MkDir(ROOT);MkDir(ROOT "/saves");MkDir(MUSIC);
  logfile=fopen(LOG,"w");
  note(RNRR_VITA_AOT?"B004 native host: private AOT":"B004 native host: interpreter compatibility");
  if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_TIMER)<0)Die(SDL_GetError());
  window=SDL_CreateWindow("Rock N Roll Racing Vita",0,0,WIDTH,HEIGHT,SDL_WINDOW_FULLSCREEN);
  if(!window)Die(SDL_GetError());
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"linear");
  renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
  if(!renderer)renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE|SDL_RENDERER_PRESENTVSYNC);
  if(!renderer)Die(SDL_GetError());
  SDL_RendererInfo ri={0};
  if(SDL_GetRendererInfo(renderer,&ri)==0 && logfile){fprintf(logfile,"renderer=%s flags=0x%x\n",ri.name,(unsigned)ri.flags);fflush(logfile);}
  apu_mutex=SDL_CreateMutex();
  if(!apu_mutex)Die(SDL_GetError());
  sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
  uint8_t *rom=load_rom();
  if(!rom){error_screen("ROM missing or invalid. See port.log.");goto done;}
  patch30=RnrrRomPatchApplyFps30(rom,ROM_SIZE);
  if(!patch30)note("30 FPS patch did not match");
  if(!RnrrRomPatchApply(rom,ROM_SIZE))note("Widescreen sprite patch did not match");
  /* AOT uses the verified patched image. Compatibility build uses the same
   * runner with its interpreter and the same patches, not a separate ROM emulator. */
  if(!RNRR_VITA_AOT||!patch30){cpu_select_interpreted_program();interp_bridge_set_scheduler_aot_policy(0);}
  FILE *music=fopen(MUSIC "/enabled","rb");
  if(music){fclose(music);setenv("RNRR_MSU1",MUSIC,1);RnrrMsuOnRomLoaded(rom,ROM_SIZE);}
  RtlSetSaveRoot(ROOT "/saves");
  RtlRegisterGame(&kGameInfo);
  msu1_set_rom_path(ROM);
  if(!SnesInit(rom,ROM_SIZE)){free(rom);error_screen("Runtime initialization failed; see port.log");goto done;}
  free(rom);
  note("SnesInit OK");
  RnrrSetOverclock(100);
  apply_profile();
  note(profile_names[profile]);
  g_config.new_renderer=true;
  g_config.display_aspect=0;
  RtlSetPadConnected(0,1);RtlSetPadConnected(1,0);
  RtlReadSram();
  SDL_AudioSpec want={0},have={0};want.freq=48000;want.format=AUDIO_S16SYS;want.channels=2;want.samples=1024;want.callback=audio_cb;
  SDL_AudioDeviceID audio=SDL_OpenAudioDevice(NULL,0,&want,&have,0);
  if(audio)RtlSetAudioOutputRate(have.freq);else note(SDL_GetError());
  perf_reset();
  uint16_t last=0;
  unsigned count=0;int running=1;
  while(running){
    SDL_Event e;while(SDL_PollEvent(&e))if(e.type==SDL_QUIT)running=0;
    if(!running)break;
    uint16_t pad=pad_read(),edge=pad&~last;last=pad;
    if((pad&(RNRR_SELECT|RNRR_START))==(RNRR_SELECT|RNRR_START)){running=0;break;}
    if(pad&RNRR_SELECT){
      if(edge&RNRR_TRIANGLE){profile=(profile+1)%4;apply_profile();note(profile_names[profile]);}
      if(pad&RNRR_TRIANGLE)pad&=~(RNRR_TRIANGLE|RNRR_SELECT);
      if(edge&RNRR_L)note(save_state()?"Save OK":"Save failed");
      if(edge&RNRR_R){if(RtlLoadSnapshot(SAVE)){RnrrOnReset();note("Load OK");}else note("Load failed");}
      if(pad&(RNRR_L|RNRR_R))pad=0;
    }
    /* RtlRunFrame returns false on ordinary completed frames in this pinned runner. */
    const uint64_t t0=SDL_GetPerformanceCounter();
    RtlRunFrame(pad);
    const uint64_t t1=SDL_GetPerformanceCounter();
    if(g_watchdog_tripped){note("Guest watchdog tripped");break;}
    ++count;
    RnrrPrepareFrame(WIDTH,HEIGHT,&frame_w,&frame_h);
    PpuBeginDrawing(g_snes->ppu,(uint8_t*)field,frame_w*4,kPpuRenderFlags_NewRenderer|kPpuRenderFlags_NoSpriteLimits);
    PpuSetExtraSpace(g_snes->ppu,(uint16_t)((frame_w-256)/2));
    RnrrBeginSimFrame(count);
    if(profile==0){
      /* Keep the real beam/HDMA raster; omit observer, frame history,
       * widescreen tile-cache and duplicate full-frame composition. */
      snes_beam_frame_driver_draw_ppu_frame();
      present_pixels=field;
    }else{
      GameDrawPpuFrame();RnrrEndSimFrame((uint8_t*)field,count);
      RnrrDrawFrame((uint8_t*)frame,frame_w*4,(uint8_t*)field,frame_w,frame_h,1.0);
      present_pixels=frame;
    }
    const uint64_t t2=SDL_GetPerformanceCounter();
    perf_sum[0]+=t1-t0;perf_sum[1]+=t2-t1;
    present();
    const uint64_t end=SDL_GetPerformanceCounter(),freq=SDL_GetPerformanceFrequency();
    if(end-t0>perf_peak)perf_peak=end-t0;
    perf_count++;
    if(freq && end-perf_start>=freq*2 && logfile){
      const double secs=(double)(end-perf_start)/freq;
      const double ms=1000.0/freq/perf_count;
      fprintf(logfile,"PERF profile=%s frame=%u race=%d width=%d fps=%.2f guest_ms=%.3f raster_ms=%.3f filter_ms=%.3f upload_ms=%.3f present_ms=%.3f peak_ms=%.3f\n",
        profile_names[profile],count,RnrrInRace(),frame_w,perf_count/secs,
        perf_sum[0]*ms,perf_sum[1]*ms,perf_sum[2]*ms,perf_sum[3]*ms,perf_sum[4]*ms,perf_peak*1000.0/freq);
      fflush(logfile);perf_reset();
    }
    if(count==4 && audio)SDL_PauseAudioDevice(audio,0);
    if(count==1||count%600==0){if(logfile){fprintf(logfile,"frame=%u race=%d width=%d\n",count,RnrrInRace(),frame_w);fflush(logfile);}}
  }
  if(audio)SDL_CloseAudioDevice(audio);
  RtlWriteSram();
  note("Game loop ended");
done:
  if(texture)SDL_DestroyTexture(texture);
  if(renderer)SDL_DestroyRenderer(renderer);
  if(window)SDL_DestroyWindow(window);
  if(apu_mutex)SDL_DestroyMutex(apu_mutex);
  SDL_Quit();if(logfile)fclose(logfile);
  return 0;
}
