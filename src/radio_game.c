/* Radio-only adapter. Upstream patch groups are compiled but only gCRG is applied. */
#include "lang.h"
#define main vipatch_original_main_unused
#include "../vendor/vipatch/vipatch.c"
#undef main
/* the fork keeps its state in vi-spr; the upstream include names vi-ytm, where a fresh console has
   no directory (fopen failed and the log of the radio side was lost) */
#undef DIR_
#define DIR_ "/data/vi-spr"
#include <pthread.h>
#include "radio_game.h"
#include "namehook.h"
static pthread_mutex_t radio_mutex=PTHREAD_MUTEX_INITIALIZER;
static int radio_attached;
static int name_ready;
struct stream_ring {uint64_t mallocfn,ring;uint32_t w,r,target,clock;float gain;uint32_t have,lock,magic;uint32_t calls,hits,under,allocs,flushreq,flushseen,frames,lastch;};
static int ring_read(struct stream_ring *s){return radio_attached&&g_pid>0&&!kernel_proc_copyout(g_pid,(intptr_t)(g_base+RI_ST),s,sizeof *s)&&s->magic==RI_MAGIC&&s->ring;}
/* The ring is game heap from malloc: pages the game has not touched yet have no physical page, so phys_rw (page-table
   walk) fails there. proc copyin faults them in like the upstream player does; phys_rw is only the fallback. */
static int ring_write(uint64_t va,const void *src,size_t n){
 if(!kernel_proc_copyin(g_pid,(void*)src,(intptr_t)va,n))return 0;
 return phys_rw(va,(void*)src,n,1);
}
static int ring_fail_logged;
static int64_t title_t;static size_t title_frames;static char title_last[192];   /* when the song title last changed; frames pushed since */
int radio_pcm_push(const int16_t *pcm,size_t frames){
 pthread_mutex_lock(&radio_mutex);struct stream_ring s;int n=-1;
 if(!title_frames&&lv_hold(now_ms(),title_t)){pthread_mutex_unlock(&radio_mutex);return 0;}   /* the label hop's silence before the song, not in it */
 if(ring_read(&s)){
  uint32_t q=s.w-s.r;
  if(q>65536){uint32_t w=s.r;if(!phys_rw(g_base+RI_ST+0x10,&w,4,1)){lg("radio ring: w %u r %u out of step: restarted at the read position",s.w,s.r);s.w=w;q=0;}}
  if(q<14400){size_t take=14400-q;if(take>frames)take=frames;uint32_t at=s.w&65535,first=65536-at;if(first>take)first=(uint32_t)take;
   if(!ring_write(s.ring+0xc00+(uint64_t)at*4,pcm,(size_t)first*4)&&
     (first==take||!ring_write(s.ring+0xc00,pcm+first*2,(take-first)*4))){
      uint32_t w=s.w+(uint32_t)take;if(!phys_rw(g_base+RI_ST+0x10,&w,4,1)){n=(int)take;title_frames+=take;}
   }else if(ring_fail_logged++<5)lg("radio ring: PCM write failed at ring %llx frame %u (%zu frames)",(unsigned long long)s.ring,at,take);
  }else n=0;
 }
 pthread_mutex_unlock(&radio_mutex);return n;
}
void radio_pcm_flush(void){pthread_mutex_lock(&radio_mutex);struct stream_ring s;if(ring_read(&s)){uint32_t req=s.flushreq+1;kernel_proc_copyin(g_pid,&req,(intptr_t)(g_base+RI_ST+0x40),4);}pthread_mutex_unlock(&radio_mutex);}
void radio_volume(int v){if(v<0)v=0;if(v>200)v=200;float gain=(float)v/100/32768;pthread_mutex_lock(&radio_mutex);if(radio_attached)kernel_proc_copyin(g_pid,&gain,(intptr_t)(g_base+RI_ST+0x20),4);pthread_mutex_unlock(&radio_mutex);}
static char radio_station[160];
void radio_notify(const char *text){notify_t n;memset(&n,0,sizeof n);snprintf(n.msg,sizeof n.msg,"%s",text?text:"");lg("NOTE %s",n.msg);sceKernelSendNotificationRequest(0,&n,sizeof n,0);}
void radio_station_name(const char *name){pthread_mutex_lock(&radio_mutex);snprintf(radio_station,sizeof radio_station,"%s",name?name:"");if(radio_attached)phys_rw(g_base+RI_STN,radio_station,strlen(radio_station)+1,1);pthread_mutex_unlock(&radio_mutex);}
void radio_track_title(const char *title,const char *artist){char text[192],art[192];snprintf(text,sizeof text,"%s",title?title:"");snprintf(art,sizeof art,"%s",artist?artist:"");pthread_mutex_lock(&radio_mutex);if(strcmp(text,title_last)){snprintf(title_last,sizeof title_last,"%s",text);title_t=now_ms();title_frames=0;}if(radio_attached){phys_rw(g_base+RI_STN,radio_station,strlen(radio_station)+1,1);phys_rw(g_base+RI_ART,art,strlen(art)+1,1);phys_rw(g_base+RI_STG,text,strlen(text)+1,1);}pthread_mutex_unlock(&radio_mutex);}
int radio_game_diag(char *out,size_t cap){pthread_mutex_lock(&radio_mutex);struct stream_ring s;int ok=ring_read(&s);if(!ok)memset(&s,0,sizeof s);
 int n=snprintf(out,cap,"{\"attached\":%d,\"own\":%d,\"rc_state\":%d,\"inject\":%d,\"station\":\"%llx\",\"target\":%u,\"name_hook\":%d,\"ring\":\"%llx\",\"w\":%u,\"r\":%u,\"calls\":%u,\"hits\":%u,\"under\":%u,\"allocs\":%u,\"frames\":%u}",
  radio_attached,g_own,g_rc_state,g_ri,(unsigned long long)g_ri_st,g_ri_target,name_ready,(unsigned long long)s.ring,s.w,s.r,s.calls,s.hits,s.under,s.allocs,s.frames);
 pthread_mutex_unlock(&radio_mutex);return n;}
int radio_game_status(uint32_t v[8]){pthread_mutex_lock(&radio_mutex);struct stream_ring s;int ok=ring_read(&s);memset(v,0,32);if(ok){v[0]=s.w;v[1]=s.r;v[2]=s.target;v[3]=s.calls;v[4]=s.hits;v[5]=s.under;v[6]=s.frames;v[7]=(uint32_t)g_pid;}pthread_mutex_unlock(&radio_mutex);return ok;}
/* Name: hook the names lookup for key 0xFD094486, record the game's real text object (CAP_RES) and let VI-Patch's
   ri_label swap its string pointer to "Custom~n~<song>". An older build of this payload pointed the site at 0xE803000
   (a fake text object the wheel did not draw); that jump is replaced by the new one. */
#define NAME_CAVE     0xE803400u
#define NAME_CAVE_OLD 0xE803000u
#define NAME_SITE     0x1F6B340u
static void name_jmp(uint8_t j[8],uint32_t cave){int32_t rel=(int32_t)(cave-(NAME_SITE+5));j[0]=0xe9;memcpy(j+1,&rel,4);j[5]=j[6]=j[7]=0x90;}
static int name_install(void){
 const uint64_t cave=g_base+NAME_CAVE,site=g_base+NAME_SITE;
 static const uint8_t orig[8]={0x55,0x48,0x89,0xe5,0x41,0x57,0x41,0x56};
 uint8_t cur[8],jmp[8],old_jmp[8];name_jmp(jmp,NAME_CAVE);name_jmp(old_jmp,NAME_CAVE_OLD);
 if(phys_rw(site,cur,8,0)){lg("radio name: lookup site unreadable");return 0;}
 if(memcmp(cur,orig,8)&&memcmp(cur,jmp,8)&&memcmp(cur,old_jmp,8)){lg("radio name: lookup occupied by another patch; left alone: site %x bytes %02x %02x %02x %02x %02x %02x %02x %02x (base %llx)",NAME_SITE,cur[0],cur[1],cur[2],cur[3],cur[4],cur[5],cur[6],cur[7],(unsigned long long)g_base);return 0;}
 uint8_t have[sizeof NAME_CODE];if(phys_rw(cave,have,sizeof have,0)){lg("radio name: cave unreadable");return 0;}
 if(memcmp(have,NAME_CODE,sizeof have)){
  if(!memcmp(cur,jmp,8)){lg("radio name: site jumps to a cave with other code: left alone");return 0;}
  for(size_t i=0;i<sizeof have;i++)if(have[i]){lg("radio name: cave %x not free: left alone",NAME_CAVE);return 0;}
  if(phys_rw(cave,(void*)NAME_CODE,sizeof NAME_CODE,1)){lg("radio name: cave write failed");return 0;}
 }
 if(memcmp(cur,jmp,8)){static const uint8_t z[0x10];phys_rw(g_base+CAP_RES,(void*)z,sizeof z,1);if(phys_rw(site,jmp,8,1)){lg("radio name: site write failed");return 0;}}
 g_rc_cap=2;lg("radio name: real text object capture on (site %x -> %x)%s",NAME_SITE,NAME_CAVE,memcmp(cur,old_jmp,8)?"":", old fake-object hook replaced");return 1;
}
/* An earlier payload (or the previous launch of this one) may have left the capture jump in the game.
   Its cave is still there, so adopt it instead of installing a second hook over it. */
static int capture_adopt(void){
 uint8_t site[8];
 if(phys_rw(g_base+CAP_SITE,site,8,0)||memcmp(site,CAP_SITE_NEW,8))return 0;
 g_rc_cap=1;lg("radio name: capture left by an earlier payload adopted");
 return 1;
}
/* The vendored VI-Patch has its own capture cave (site -> CAP_CAVE); when that jump is in place the label
   works through rc_cap_install/rc_cap_poll and the fork's cave must not touch the site. */
static int capture_pending(void){
 uint8_t site[8];
 if(phys_rw(g_base+CAP_SITE,site,8,0))return 0;
 return !memcmp(site,CAP_SITE_NEW,8)||!memcmp(site,CAP_SITE_PAY,8);
}
/* First wheel view: the object is usually at the same VA every launch (lowbit); fill the slot if it is that object. */
static void name_prefill(void){
 static int64_t next;uint64_t obj=0,vt=0,str=0;char tail[20]={0};
 if(now_ms()<next||phys_rw(g_base+CAP_RES,&obj,8,0)||obj)return;next=now_ms()+2000;
 if(!rc_rd(RI_LBL_OBJ,&vt,8)&&vt==g_base+0xA7B7D20u-0x400000u&&!rc_rd(RI_LBL_OBJ+8,&str,8)&&str&&!rc_rd(str+7,tail,19)&&!memcmp(tail,"illy Mud Club Radio",19)){
  uint64_t o=RI_LBL_OBJ;phys_rw(g_base+CAP_RES,&o,8,1);lg("radio name: text object %llx found before the first wheel view",(unsigned long long)o);}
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
 (void)unused;g_log=fopen(DIR_ "/payload.log","w");lg("Miami SpotifyRadio native radio-only adapter; firmware %08x",kernel_get_fw_version());
 for(unsigned i=0;i<sizeof GROUPS/sizeof GROUPS[0];i++)g_on[i]=!strcmp(GROUPS[i].name,"Custom radio");
 for(;;){pid_t pid=find_game();if(pid<=0){usleep(500000);continue;}
  pthread_mutex_lock(&radio_mutex);g_pid=pid;g_base=eboot_base(pid);g_cr3=proc_cr3(pid);g_game=1;radio_attached=0;
  g_rc_state=0;g_rc_stable=0;g_rc_obj=0;g_rc_play=0;g_rc_cap=0;g_ri=0;g_ri_st=0;g_ri_target=0xffff;g_ri_blank=0;g_lbl_obj=0;g_lbl_orig=0;g_lbl_last[0]=0;g_lbl_pre=0;g_lbl_on=0;g_ic=0;g_ic_tex=0;g_ic_slot=0;g_rbm_dirty=1;memset(g_rbm,0,sizeof g_rbm);lv_reset();g_own_pending=0;
  int supported=g_base==0x400000&&g_cr3;int ready=0;
  if(!supported)lg("radio-only attach pid %d base %llx: not the supported game build, radio off",pid,(unsigned long long)g_base);
  pthread_mutex_unlock(&radio_mutex);
  /* The own block is made through the game's pad thread: only once the game has finished starting, retried every 3 s; a
     payload started before the game no longer gives up on this launch. "Finished starting" as VI-Patch's own_tick has it:
     timecycle modifier table filled and the same count on two reads running, plus the radio object with its full station
     list. Made earlier (station list only), while the game still maps memory as it loads, kernel_mprotect could miss the
     block (console, 2026-12-03: mprotect -1, radio off that launch). */
  int64_t next_try=0;int tries=0,last_mods=-1;
  while(supported&&!ready&&find_game()==pid){
   if(now_ms()<next_try){usleep(200000);continue;}next_try=now_ms()+3000;
   uint64_t obj=0;uint32_t count=0;
   pthread_mutex_lock(&radio_mutex);
   struct cf_mem cm={cf_prd,cf_pwr,NULL,g_base};int mods=cf_mods_count(&cm),stable=mods>0&&mods==last_mods;last_mods=mods;
   if(stable&&!phys_rw(g_base+0xDCEC6C0u,&obj,8,0)&&obj&&!phys_rw(obj+0x840,&count,4,0)&&count>=100&&count<=255){
    int own=own_ensure(pid,g_base);
    if(own>0){struct pgroup g={"Custom radio",0,sizeof gCRG/sizeof gCRG[0],gCRG};int st=group_state(g_base,&g);
     ready=st==S_DONE||radio_patches_active()||(st==S_ORIG&&!apply_group(g_base,&g));
     lg("radio-only attach pid %d base %llx stations %u group state %d ready %d",pid,(unsigned long long)g_base,count,st,ready);
     if(!ready)supported=0;
    }else if(own==0||++tries>40){lg("radio-only attach: own block not available (%d): radio off this launch",own);supported=0;}
   }
   /* a payload replaced or a game state left mid-hop by an older build: the hop station's song line back (the station
      bitmap is rewritten from zero by rbm_sync: only Custom plays our song) */
   if(ready){uint64_t z=0;phys_rw(g_base+RI_BLANK_HOP,&z,8,1);}
   radio_attached=ready;name_ready=ready?(name_install()||capture_adopt()||capture_pending()):0;if(ready&&name_ready&&!g_rc_cap)lg("radio name: using the VI-Patch capture path");
   pthread_mutex_unlock(&radio_mutex);
  }
  int64_t slow=0,fast=0,icon_t=0;
  while(find_game()==pid){pthread_mutex_lock(&radio_mutex);if(ready){int64_t t=now_ms();if(t>=slow){slow=t+1000;rc_tick();}if(t>=fast){fast=t+250;rc_fast();}rc_pad();if(name_ready&&g_rc_state==2&&g_ri==1){name_prefill();ri_label();lv_tick();if(t>=icon_t){icon_t=t+250;ri_icon();}ic_follow();}}pthread_mutex_unlock(&radio_mutex);usleep(50000);}
  pthread_mutex_lock(&radio_mutex);radio_attached=0;g_game=0;g_pid=-1;g_own=0;pthread_mutex_unlock(&radio_mutex);
 }
 return NULL;
}
