/* Radio-only adapter. Upstream patch groups are compiled but only gCRG is applied. */
#define main vipatch_original_main_unused
#include "../vendor/vipatch/vipatch.c"
#undef main
#include <pthread.h>
#include "radio_game.h"
#include "namehook.h"
static pthread_mutex_t radio_mutex=PTHREAD_MUTEX_INITIALIZER;
static int radio_attached;
static int name_ready;
static unsigned name_buf;
static void name_text(const char *title);
struct stream_ring {uint64_t mallocfn,ring;uint32_t w,r,target,clock;float gain;uint32_t have,lock,magic;uint32_t calls,hits,under,allocs,flushreq,flushseen,frames,lastch;};
static int ring_read(struct stream_ring *s){return radio_attached&&g_pid>0&&!kernel_proc_copyout(g_pid,(intptr_t)(g_base+RI_ST),s,sizeof *s)&&s->magic==RI_MAGIC&&s->ring;}
/* The ring is game heap from malloc: pages the game has not touched yet have no physical page, so phys_rw (page-table
   walk) fails there. proc copyin faults them in like the upstream player does; phys_rw is only the fallback. */
static int ring_write(uint64_t va,const void *src,size_t n){
 if(!kernel_proc_copyin(g_pid,(void*)src,(intptr_t)va,n))return 0;
 return phys_rw(va,(void*)src,n,1);
}
static int ring_fail_logged;
int radio_pcm_push(const int16_t *pcm,size_t frames){
 pthread_mutex_lock(&radio_mutex);struct stream_ring s;int n=-1;
 if(ring_read(&s)){
  uint32_t q=s.w-s.r;
  if(q>65536){uint32_t w=s.r;if(!phys_rw(g_base+RI_ST+0x10,&w,4,1)){lg("radio ring: w %u r %u out of step: restarted at the read position",s.w,s.r);s.w=w;q=0;}}
  if(q<14400){size_t take=14400-q;if(take>frames)take=frames;uint32_t at=s.w&65535,first=65536-at;if(first>take)first=(uint32_t)take;
   if(!ring_write(s.ring+0xc00+(uint64_t)at*4,pcm,(size_t)first*4)&&
     (first==take||!ring_write(s.ring+0xc00,pcm+first*2,(take-first)*4))){
      uint32_t w=s.w+(uint32_t)take;if(!phys_rw(g_base+RI_ST+0x10,&w,4,1))n=(int)take;
   }else if(ring_fail_logged++<5)lg("radio ring: PCM write failed at ring %llx frame %u (%zu frames)",(unsigned long long)s.ring,at,take);
  }else n=0;
 }
 pthread_mutex_unlock(&radio_mutex);return n;
}
void radio_pcm_flush(void){pthread_mutex_lock(&radio_mutex);struct stream_ring s;if(ring_read(&s)){uint32_t req=s.flushreq+1;kernel_proc_copyin(g_pid,&req,(intptr_t)(g_base+RI_ST+0x40),4);}pthread_mutex_unlock(&radio_mutex);}
void radio_volume(int v){if(v<0)v=0;if(v>100)v=100;float gain=(float)v/100/32768;pthread_mutex_lock(&radio_mutex);if(radio_attached)kernel_proc_copyin(g_pid,&gain,(intptr_t)(g_base+RI_ST+0x20),4);pthread_mutex_unlock(&radio_mutex);}
void radio_track_title(const char *title){char text[192];snprintf(text,sizeof text,"%s",title);pthread_mutex_lock(&radio_mutex);if(radio_attached)kernel_proc_copyin(g_pid,text,(intptr_t)(g_base+RI_STG),strlen(text)+1);if(name_ready)name_text(title);pthread_mutex_unlock(&radio_mutex);}
int radio_game_diag(char *out,size_t cap){pthread_mutex_lock(&radio_mutex);struct stream_ring s;int ok=ring_read(&s);if(!ok)memset(&s,0,sizeof s);
 int n=snprintf(out,cap,"{\"attached\":%d,\"own\":%d,\"rc_state\":%d,\"inject\":%d,\"station\":\"%llx\",\"target\":%u,\"name_hook\":%d,\"ring\":\"%llx\",\"w\":%u,\"r\":%u,\"calls\":%u,\"hits\":%u,\"under\":%u,\"allocs\":%u,\"frames\":%u}",
  radio_attached,g_own,g_rc_state,g_ri,(unsigned long long)g_ri_st,g_ri_target,name_ready,(unsigned long long)s.ring,s.w,s.r,s.calls,s.hits,s.under,s.allocs,s.frames);
 pthread_mutex_unlock(&radio_mutex);return n;}
int radio_game_status(uint32_t v[8]){pthread_mutex_lock(&radio_mutex);struct stream_ring s;int ok=ring_read(&s);memset(v,0,32);if(ok){v[0]=s.w;v[1]=s.r;v[2]=s.target;v[3]=s.calls;v[4]=s.hits;v[5]=s.under;v[6]=s.frames;v[7]=(uint32_t)g_pid;}pthread_mutex_unlock(&radio_mutex);return ok;}
/* A radio-only name lookup: same return-object ABI as upstream g_names, no settings tab. */
static void name_text(const char *title){
 char text[192];snprintf(text,sizeof text,"Custom%s%.174s",title&&*title?"~n~":"",title?title:"");
 for(size_t i=title&&*title?9:6;text[i];i++)if(text[i]=='~')text[i]=' ';
 uint64_t addr=g_base+0xe803180+(name_buf++&1)*0x100;
 if(!phys_rw(addr,text,strlen(text)+1,1))phys_rw(g_base+0xe803108,&addr,8,1);
}
static int name_install(void){
 const uint64_t cave=g_base+0xe803000,site=g_base+0x1f6b340,obj=g_base+0xe803100,vt=g_base+0xe803140;
 const uint8_t orig[8]={0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56};
 uint8_t current[8],jmp[8]={0xe9,0,0,0,0,0x90,0x90,0x90};int32_t rel=(int32_t)(cave-site-5);memcpy(jmp+1,&rel,4);
 if(phys_rw(site,current,8,0)){lg("radio name: lookup site unreadable");return 0;}
 if(memcmp(current,orig,8)&&memcmp(current,jmp,8)){lg("radio name: lookup occupied by another patch; left alone");return 0;}
 uint8_t old[sizeof NAME_CODE];if(phys_rw(cave,old,sizeof old,0)){lg("radio name: cave %llx unreadable",(unsigned long long)cave);return 0;}
 if(memcmp(old,NAME_CODE,sizeof old)){for(size_t i=0;i<sizeof old;i++)if(old[i]){if(!memcmp(current,jmp,8)){lg("radio name: site jumps to a cave with other code: left alone");return 0;}lg("radio name: cave held other bytes (older build, site not ours): rewritten");break;}if(phys_rw(cave,(void*)NAME_CODE,sizeof NAME_CODE,1)){lg("radio name: cave write failed");return 0;}}
 uint64_t funcs[8];for(int i=0;i<8;i++)funcs[i]=cave+0x70;funcs[2]=cave+0x50;
 uint64_t object[2]={vt,g_base+0xe803180};
 if(phys_rw(vt,funcs,sizeof funcs,1)||phys_rw(obj,object,sizeof object,1)){lg("radio name: object write failed");return 0;}
 name_text("");if(phys_rw(site,jmp,8,1)){lg("radio name: site write failed");return 0;}
 lg("radio name: Custom + track title installed, radio-only lookup");return 1;
}
static int radio_patches_active(void){
 for(unsigned i=0;i<sizeof gCRG/sizeof gCRG[0];i++){
  const struct pline *p=&gCRG[i];
  if(p->rva==NOTRACK_SITE){uint8_t b[7];if(!phys_rw(g_base+p->rva,b,7,0)&&!memcmp(b,RI_BLANK_JMP,7))continue;}
  uint8_t want[2048],got[2048];if(p->n>2048)return 0;hexb(p->new_,want,sizeof want);
  if(phys_rw(g_base+p->rva,got,p->n,0)||memcmp(want,got,p->n)){lg("radio reattach: patch at %x is not ours",p->rva);return 0;}
 }
 return 1;
}
void *radio_game_run(void *unused){
 (void)unused;g_log=fopen(DIR_ "/payload.log","w");lg("VI-YTM native radio-only adapter; firmware %08x",kernel_get_fw_version());
 for(unsigned i=0;i<sizeof GROUPS/sizeof GROUPS[0];i++)g_on[i]=!strcmp(GROUPS[i].name,"Custom radio");
 for(;;){pid_t pid=find_game();if(pid<=0){usleep(500000);continue;}
  pthread_mutex_lock(&radio_mutex);g_pid=pid;g_base=eboot_base(pid);g_cr3=proc_cr3(pid);g_game=1;radio_attached=0;
  g_rc_state=0;g_rc_stable=0;g_rc_obj=0;g_rc_play=0;g_rc_cap=0;g_ri=0;g_ri_st=0;g_ri_target=0xffff;g_ri_blank=0;g_lbl_obj=0;g_lbl_orig=0;g_lbl_last[0]=0;g_lbl_pre=0;g_lbl_on=0;g_ic=0;g_ic_tex=0;g_ic_slot=0;g_rbm_dirty=1;memset(g_rbm,0,sizeof g_rbm);lv_reset();g_own_pending=0;
  int supported=g_base==0x400000&&g_cr3;int ready=0;
  if(!supported)lg("radio-only attach pid %d base %llx: not the supported game build, radio off",pid,(unsigned long long)g_base);
  pthread_mutex_unlock(&radio_mutex);
  /* The own block is made through the game's pad thread: only once the game has finished starting (radio object with
     its full station list), retried every 3 s; a payload started before the game no longer gives up on this launch. */
  int64_t next_try=0;int tries=0;
  while(supported&&!ready&&find_game()==pid){
   if(now_ms()<next_try){usleep(200000);continue;}next_try=now_ms()+3000;
   uint64_t obj=0;uint32_t count=0;
   pthread_mutex_lock(&radio_mutex);
   if(!phys_rw(g_base+0xDCEC6C0u,&obj,8,0)&&obj&&!phys_rw(obj+0x840,&count,4,0)&&count>=100&&count<=255){
    int own=own_ensure(pid,g_base);
    if(own>0){struct pgroup g={"Custom radio",0,sizeof gCRG/sizeof gCRG[0],gCRG};int st=group_state(g_base,&g);
     ready=st==S_DONE||radio_patches_active()||(st==S_ORIG&&!apply_group(g_base,&g));
     lg("radio-only attach pid %d base %llx stations %u group state %d ready %d",pid,(unsigned long long)g_base,count,st,ready);
     if(!ready)supported=0;
    }else if(own==0||++tries>40){lg("radio-only attach: own block not available (%d): radio off this launch",own);supported=0;}
   }
   radio_attached=ready;name_ready=ready?name_install():0;
   pthread_mutex_unlock(&radio_mutex);
  }
  int64_t slow=0,fast=0;
  while(find_game()==pid){pthread_mutex_lock(&radio_mutex);if(ready){int64_t t=now_ms();if(t>=slow){slow=t+1000;rc_tick();}if(t>=fast){fast=t+250;rc_fast();}rc_pad();}pthread_mutex_unlock(&radio_mutex);usleep(50000);}
  pthread_mutex_lock(&radio_mutex);radio_attached=0;g_game=0;g_pid=-1;g_own=0;pthread_mutex_unlock(&radio_mutex);
 }
 return NULL;
}
