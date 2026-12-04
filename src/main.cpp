#include "source.h"
#include "lang.h"
#include "homeapp.h"
#include "account.h"
#include "decode.h"
#include "radio_game.h"
#include "web_ui.h"
#include "bg_jpg.h"
#include "yt/log.hpp"
#include "third_party/yyjson/yyjson.h"
#include <curl/curl.h>
#include <mutex>
#include <memory>
#include <thread>
#include <future>
#include <chrono>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <strings.h>
#include <cctype>
#include <algorithm>
static const char *ROOT="/data/vi-ytm";
static std::mutex mutex_;
static std::atomic<unsigned> generation{1};
static std::vector<Track> queue_;
static std::string url_,pending_,saved_track_,title_,name_,state_,error_;
static std::atomic<unsigned> load_gen{0};
static std::string pending_name_;   /* the title the page showed for the playlist it loads (mixes have no title of their own) */
static size_t index_=0,saved_index_=0;
static int volume_=100;
static bool paused_=false,stopped_=true;
static void wait_ms(int ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));}
static std::string quote(const std::string&s){std::string o="\"";const char*h="0123456789abcdef";for(unsigned char c:s){if(c=='"'||c=='\\'){o+='\\';o+=c;}else if(c<32){o+="\\u00";o+=h[c>>4];o+=h[c&15];}else o+=c;}return o+'"';}
static std::string string_get(yyjson_val *v,const char*k){auto*x=yyjson_obj_get(v,k);const char*s=yyjson_get_str(x);return s?s:"";}
static void save_locked(){std::string s="{\"url\":"+quote(url_)+",\"volume\":"+std::to_string(volume_)+",\"index\":"+std::to_string(index_)+",\"track\":"+quote(index_<queue_.size()?queue_[index_].id:std::string())+",\"name\":"+quote(name_)+"}";FILE*f=fopen("/data/vi-ytm/settings.json.tmp","w");if(f){bool ok=fwrite(s.data(),1,s.size(),f)==s.size();if(fclose(f))ok=false;if(ok)rename("/data/vi-ytm/settings.json.tmp","/data/vi-ytm/settings.json");}}
static void load_settings(){FILE*f=fopen("/data/vi-ytm/settings.json","r");if(!f)return;char b[4096];size_t n=fread(b,1,sizeof b,f);fclose(f);yyjson_doc*d=yyjson_read(b,n,0);if(!d)return;auto*r=yyjson_doc_get_root(d);pending_=string_get(r,"url");auto*v=yyjson_obj_get(r,"volume");if(yyjson_is_int(v))volume_=std::max(0,std::min(200,(int)yyjson_get_int(v)));auto*ix=yyjson_obj_get(r,"index");if(yyjson_is_int(ix)&&yyjson_get_int(ix)>=0)saved_index_=(size_t)yyjson_get_int(ix);saved_track_=string_get(r,"track");name_=string_get(r,"name");yyjson_doc_free(d);radio_station_name(name_.c_str());}
static void action(const std::string&a,int value){
 bool flush=false;int volume=-1;
 {std::lock_guard<std::mutex> lock(mutex_);
 if(a=="volume"){volume_=std::max(0,std::min(200,value));volume=volume_;save_locked();}
 else if(a=="pause"){paused_=true;state_=L("En pausa","Paused");flush=true;}
 else if(a=="resume"){paused_=false;stopped_=false;state_=L("Reproduciendo","Playing");}
 else if(a=="stop"){stopped_=true;state_=L("Detenido","Stopped");generation++;flush=true;}
 else if(!queue_.empty()){
  if(a=="next")index_=(index_+1)%queue_.size();else if(a=="prev")index_=(index_+queue_.size()-1)%queue_.size();else if(a=="play"&&value>=0&&(size_t)value<queue_.size())index_=(size_t)value;else return;
  paused_=false;stopped_=false;generation++;flush=true;
 }}
 if(flush)radio_pcm_flush();if(volume>=0)radio_volume(volume);
}
/* a song picked from the search: plays now, then the radio goes on with the queue it had (the song is put right after
   the current one; with an empty queue it is the queue) */
static void play_now(const Track &track){
 {std::lock_guard<std::mutex> lock(mutex_);
  if(queue_.empty()){queue_={track};index_=0;}else{index_=std::min(index_+1,queue_.size());queue_.insert(queue_.begin()+(long)index_,track);}
  paused_=false;stopped_=false;error_.clear();generation++;save_locked();}
 radio_pcm_flush();
}
static std::string url_decode(const std::string&s){std::string o;for(size_t i=0;i<s.size();i++){if(s[i]=='+')o+=' ';else if(s[i]=='%'&&i+2<s.size()&&isxdigit((unsigned char)s[i+1])&&isxdigit((unsigned char)s[i+2])){o+=(char)strtol(s.substr(i+1,2).c_str(),nullptr,16);i+=2;}else o+=s[i];}return o;}
static std::string status(){uint32_t ring[8];int ready=radio_game_status(ring);char diag[512];radio_game_diag(diag,sizeof diag);std::lock_guard<std::mutex> lock(mutex_);std::string s="{\"pid\":"+std::to_string(getpid())+",\"state\":"+quote(state_)+",\"title\":"+quote(title_)+",\"error\":"+quote(error_)+",\"url\":"+quote(url_)+",\"index\":"+std::to_string(index_)+",\"volume\":"+std::to_string(volume_)+",\"game_ready\":"+(ready?"true":"false")+",\"audio_blocks\":"+std::to_string(ring[6])+",\"name\":"+quote(name_)+",\"lang\":\""+(ui_es()?"es":"en")+"\",\"paused\":"+(paused_?"true":"false")+",\"stopped\":"+(stopped_?"true":"false")+",\"account\":"+account_json()+",\"game\":"+diag+",\"queue\":[";for(size_t i=0;i<queue_.size();i++){if(i)s+=',';s+="{\"id\":"+quote(queue_[i].id)+",\"title\":"+quote(queue_[i].title)+",\"artist\":"+quote(queue_[i].artist)+"}";}return s+"]}";}
/* one playlist load (its own thread): plays as soon as the first page is in, the rest is added while it plays; a newer
   load (load_gen) stops it. The saved song is looked for in every page until found. */
static void loader(std::string load,std::string hint,unsigned mine){
 std::string name,error;bool first=true,restoring;
 {std::lock_guard<std::mutex> lock(mutex_);restoring=!saved_track_.empty()&&(load==url_||url_.empty());}
 bool ok=source_playlist(load,name,error,[&](const std::vector<Track>&tracks){
  std::lock_guard<std::mutex> lock(mutex_);if(load_gen.load()!=mine)return false;
  queue_=tracks;if(first)index_=0;
  if(restoring)for(size_t i=0;i<queue_.size();i++)if(queue_[i].id==saved_track_){restoring=false;saved_track_.clear();if(index_!=i){index_=i;if(!first)generation++;}break;}
  if(first){first=false;url_=load;name_=name.empty()?hint:name;radio_station_name(name_.c_str());stopped_=false;paused_=false;error_.clear();generation++;}
  save_locked();return true;});
 std::lock_guard<std::mutex> lock(mutex_);if(load_gen.load()!=mine)return;
 if(restoring)saved_track_.clear();
 if(!ok){error_=error;state_=L("No se pudo cargar la playlist","Could not load the playlist");}
 yt::log::line("playlist %s: %zu songs, name \"%s\"%s",load.c_str(),queue_.size(),name_.c_str(),ok?"":" (failed)");
}
static void player(){
 std::future<Song> ahead;std::string ahead_id;std::shared_ptr<std::atomic<unsigned>> ahead_cancel;
 for(;;){unsigned epoch;Track track;size_t idx;std::string load,hint;
  {std::lock_guard<std::mutex> lock(mutex_);epoch=generation.load();load=pending_;pending_.clear();hint=pending_name_;pending_name_.clear();if(!load.empty())state_=L("Cargando playlist","Loading playlist");}
  if(!load.empty()){std::thread(loader,load,hint,++load_gen).detach();continue;}
  {std::lock_guard<std::mutex> lock(mutex_);if(stopped_||paused_||queue_.empty()){track={};}else{idx=index_;track=queue_[idx];state_=L("Preparando audio","Preparing audio");error_.clear();}}
  if(track.id.empty()){wait_ms(100);continue;}
  if(track.title!=track.id){radio_track_title(track.title.c_str(),track.artist.c_str());std::lock_guard<std::mutex> lock(mutex_);title_=track.title;}
  Song song;
  if(ahead.valid()){if(ahead_id!=track.id)ahead_cancel->store(1);auto cached=ahead.get();if(ahead_id==track.id&&!cached.bytes.empty())song=std::move(cached);}
  if(song.bytes.empty()&&generation.load()==epoch)song=source_song(track,generation,epoch);
  if(generation.load()!=epoch)continue;
  if(song.bytes.empty()){{std::lock_guard<std::mutex> lock(mutex_);error_=song.error;state_=L("No se pudo reproducir la cancion","Could not play the song");stopped_=true;}continue;}
  Track next;{std::lock_guard<std::mutex> lock(mutex_);if(generation.load()!=epoch)continue;title_=song.track.title;state_=L("Reproduciendo","Playing");next=queue_[(idx+1)%queue_.size()];save_locked();}
  ahead_id=next.id;ahead_cancel=std::make_shared<std::atomic<unsigned>>(0);{auto tok=ahead_cancel;ahead=std::async(std::launch::async,[next,tok]{return source_song(next,*tok,0);});}
  radio_track_title(song.track.title.c_str(),song.track.artist.c_str());
  std::string error;bool done=decode_audio(song.bytes,[&](const int16_t*pcm,size_t frames){
   size_t pos=0;while(pos<frames){if(generation.load()!=epoch)return false;bool pause,stop;int volume;{std::lock_guard<std::mutex> lock(mutex_);pause=paused_;stop=stopped_;volume=volume_;}if(stop)return false;if(pause){wait_ms(20);continue;}
    int n=radio_pcm_push(pcm+pos*2,frames-pos);if(n>0){pos+=(size_t)n;radio_volume(volume);radio_track_title(song.track.title.c_str(),song.track.artist.c_str());std::lock_guard<std::mutex> lock(mutex_);state_=L("Reproduciendo","Playing");}else{if(n<0){std::lock_guard<std::mutex> lock(mutex_);state_=L("Esperando radio del juego","Waiting for the game's radio");}wait_ms(5);}
   }return true;
  },error);
  std::lock_guard<std::mutex> lock(mutex_);if(generation.load()==epoch){if(done)index_=(idx+1)%queue_.size();else{error_=error;state_=L("Error de audio","Audio error");stopped_=true;}}
 }
}
static std::string lan_ip();
static int bind_socket(int type,int port,bool loopback){int fd=socket(AF_INET,type,0);if(fd<0)return -1;int one=1;if(type==SOCK_STREAM)setsockopt(fd,SOL_SOCKET,SO_REUSEADDR,&one,sizeof one);sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(loopback?INADDR_LOOPBACK:INADDR_ANY);if(bind(fd,(sockaddr*)&a,sizeof a)){close(fd);return -1;}return fd;}
static bool send_all(int fd,const std::string&s){size_t p=0;while(p<s.size()){ssize_t n=send(fd,s.data()+p,s.size()-p,MSG_NOSIGNAL);if(n<=0)return false;p+=(size_t)n;}return true;}
static void reply(int fd,int code,const char*type,const std::string&body,const char*cache="no-store"){std::string h="HTTP/1.1 "+std::to_string(code)+(code==200?" OK\r\n":" Error\r\n")+"Content-Type: "+type+"\r\nContent-Length: "+std::to_string(body.size())+"\r\nConnection: close\r\nCache-Control: "+cache+"\r\nX-Content-Type-Options: nosniff\r\n\r\n";send_all(fd,h);send_all(fd,body);}
static void request(int fd){
 timeval timeout{2,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof timeout);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof timeout);std::string raw;char chunk[2048];size_t end=std::string::npos;
 while((end=raw.find("\r\n\r\n"))==std::string::npos){ssize_t n=recv(fd,chunk,sizeof chunk,0);if(n<=0||raw.size()+(size_t)n>12288)return;raw.append(chunk,(size_t)n);}
 auto first=raw.find("\r\n");std::string line=raw.substr(0,first);bool get=line.rfind("GET ",0)==0,post=line.rfind("POST ",0)==0;auto space=line.find(' ');auto space2=line.find(' ',space+1);if(space==std::string::npos||space2==std::string::npos)return;std::string path=line.substr(space+1,space2-space-1);
 if(get){if(path=="/")reply(fd,200,"text/html; charset=utf-8",WEB_UI);else if(path=="/bg.jpg")reply(fd,200,"image/jpeg",std::string((const char*)BG_JPG,sizeof BG_JPG),"public, max-age=86400");else if(path=="/logo.png")reply(fd,200,"image/png",app_icon_png(),"public, max-age=86400");else if(path=="/app")reply(fd,200,"text/html; charset=utf-8",app_page(lan_ip(),9201));else if(path.rfind("/api/search?q=",0)==0){std::string q=url_decode(path.substr(14));if(q.size()>200)q.resize(200);std::string e;auto l=q.empty()?std::vector<Found>{}:source_search(q,e);std::string j="{\"error\":"+quote(e)+",\"songs\":[";for(size_t i=0;i<l.size();i++){if(i)j+=',';j+="{\"id\":"+quote(l[i].id)+",\"title\":"+quote(l[i].title)+",\"artist\":"+quote(l[i].artist)+",\"thumb\":"+quote(l[i].thumb)+"}";}reply(fd,200,"application/json; charset=utf-8",j+"]}");}else if(path=="/api/status")reply(fd,200,"application/json; charset=utf-8",status());else if(path=="/api/account/playlists"){std::string e;auto l=account_playlists(e);std::string j="{\"error\":"+quote(e)+",\"playlists\":[";for(size_t i=0;i<l.size();i++){if(i)j+=',';j+="{\"id\":"+quote(l[i].id)+",\"title\":"+quote(l[i].title)+",\"subtitle\":"+quote(l[i].subtitle)+",\"thumb\":"+quote(l[i].thumb)+"}";}reply(fd,200,"application/json; charset=utf-8",j+"]}");}else reply(fd,404,"text/plain",L("Ruta no encontrada","Not found"));return;}
 if(!post){reply(fd,405,"text/plain",L("Metodo no permitido","Method not allowed"));return;}
 size_t length=0;bool marker=false;for(size_t p=first+2;p<end;){auto e=raw.find("\r\n",p);auto h=raw.substr(p,e-p);if(!strncasecmp(h.c_str(),"Content-Length:",15)){char*tail=nullptr;long n=strtol(h.c_str()+15,&tail,10);if(n<0||n>4096||!tail||*tail){reply(fd,413,"text/plain",L("Solicitud demasiado grande","Request too large"));return;}length=(size_t)n;}if(!strncasecmp(h.c_str(),"X-VI-YTM:",9)){auto value=h.substr(9);value.erase(0,value.find_first_not_of(" \t"));if(value=="1")marker=true;}p=e+2;}
 if(!marker){reply(fd,403,"text/plain",L("Cabecera requerida","Header required"));return;}size_t body_at=end+4;while(raw.size()-body_at<length){ssize_t n=recv(fd,chunk,std::min(sizeof chunk,length-(raw.size()-body_at)),0);if(n<=0)return;raw.append(chunk,(size_t)n);}yyjson_doc*d=yyjson_read(raw.data()+body_at,length,0);if(!d){reply(fd,400,"text/plain",L("JSON no valido","Invalid JSON"));return;}auto*r=yyjson_doc_get_root(d);bool valid=false;
 if(path=="/api/load"){auto u=string_get(r,"url");if(!source_id(u,"list").empty()||source_id(u,"v").size()==11){std::lock_guard<std::mutex> lock(mutex_);pending_=u;pending_name_=string_get(r,"name").substr(0,120);generation++;valid=true;}}
 else if(path=="/api/playnow"){auto id=string_get(r,"id");if(source_id(id,"v").size()==11){play_now({id,string_get(r,"title").substr(0,200),string_get(r,"artist").substr(0,120)});valid=true;}}
 else if(path=="/api/account/login"){account_login();valid=true;}
 else if(path=="/api/account/logout"){account_logout();valid=true;}
 else if(path=="/api/action"){auto a=string_get(r,"action");int v=(int)yyjson_get_int(yyjson_obj_get(r,"value"));if(a=="next"||a=="prev"||a=="pause"||a=="resume"||a=="stop"||a=="play"||a=="volume"){action(a,v);valid=true;}}
 yyjson_doc_free(d);if(valid){if(path=="/api/load")radio_pcm_flush();reply(fd,200,"application/json","{\"ok\":true}");}else reply(fd,400,"text/plain",L("Solicitud no valida","Invalid request"));
}
static void controls(int fd){for(;;){char b[128];sockaddr_in peer{};socklen_t len=sizeof peer;ssize_t n=recvfrom(fd,b,sizeof b-1,0,(sockaddr*)&peer,&len);if(n<=0)continue;b[n]=0;std::string c=b;auto e=c.find_first_of("\r\n");if(e!=std::string::npos)c.resize(e);if(c=="next"||c=="prev"||c=="pause"||c=="resume"||c=="stop")action(c,0);else if(c.rfind("vol ",0)==0)action("volume",atoi(c.c_str()+4));else if(c=="quit"){yt::log::line("quit requested by a newer instance");_exit(0);}else if(c=="status"){std::string s=status();sendto(fd,s.data(),s.size(),0,(sockaddr*)&peer,len);}}}
/* the console's LAN address: a UDP socket "connected" to an outside address (nothing is sent) gets the address of the
   interface that would be used; 0.0.0.0 / failure = no network yet */
static std::string lan_ip(){int s=socket(AF_INET,SOCK_DGRAM,0);if(s<0)return "";sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(53);a.sin_addr.s_addr=htonl(0x08080808);std::string ip;
 if(!connect(s,(sockaddr*)&a,sizeof a)){sockaddr_in me{};socklen_t l=sizeof me;if(!getsockname(s,(sockaddr*)&me,&l)&&me.sin_addr.s_addr){char b[INET_ADDRSTRLEN];if(inet_ntop(AF_INET,&me.sin_addr,b,sizeof b))ip=b;}}close(s);return ip;}
/* at launch: a notification with the address of the web page (waits up to a minute for the network when autoloaded early) */
static void announce(){std::string ip;for(int i=0;i<60&&ip.empty();i++){ip=lan_ip();if(ip.empty())wait_ms(1000);}
 std::string msg=ip.empty()?std::string(L("Miami YTRadio: configura la radio en el puerto 9201 (http://IP-de-la-PS5:9201)","Miami YTRadio: set up the radio on port 9201 (http://PS5-IP:9201)")):std::string(L("Miami YTRadio: configura la radio en http://","Miami YTRadio: set up the radio at http://"))+ip+":9201";
 radio_notify(msg.c_str());yt::log::line("%s",msg.c_str());}
int main(){
 radio_notify(L("Miami YTRadio: arrancando…","Miami YTRadio: starting…"));
 int lock=bind_socket(SOCK_DGRAM,9118,true);
 if(lock<0){ /* an older instance runs: ask it to quit (UDP 9112) and take over, so sending the payload again updates it */
  int s=socket(AF_INET,SOCK_DGRAM,0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(9112);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
  for(int i=0;i<50&&lock<0;i++){if(s>=0&&i%10==0)sendto(s,"quit",4,0,(sockaddr*)&a,sizeof a);wait_ms(100);lock=bind_socket(SOCK_DGRAM,9118,true);}
  if(s>=0)close(s);if(lock<0){radio_notify(L("Miami YTRadio: ya hay otra copia abierta y no se cerró (UDP 9118). Reinicia la PS5 y envíalo de nuevo.","Miami YTRadio: another copy is running and did not close (UDP 9118). Restart the PS5 and send it again."));return 1;}
 }int udp=-1,server=-1;for(int i=0;i<50&&(udp<0||server<0);i++){if(udp<0)udp=bind_socket(SOCK_DGRAM,9112,true);if(server<0)server=bind_socket(SOCK_STREAM,9201,false);if(udp<0||server<0)wait_ms(100);}if(udp<0||server<0){radio_notify(udp<0?L("Miami YTRadio: el puerto UDP 9112 está ocupado (¿otro payload?). Reinicia la PS5 y envíalo de nuevo.","Miami YTRadio: UDP port 9112 is busy (another payload?). Restart the PS5 and send it again."):L("Miami YTRadio: el puerto TCP 9201 está ocupado (¿otro payload?). Reinicia la PS5 y envíalo de nuevo.","Miami YTRadio: TCP port 9201 is busy (another payload?). Restart the PS5 and send it again."));return 2;}if(listen(server,8)){radio_notify(L("Miami YTRadio: no se pudo abrir el puerto 9201.","Miami YTRadio: could not open port 9201."));return 3;}
 mkdir(ROOT,0777);mkdir("/data/vi-ytm/radio",0777);yt::log::open("/data/vi-ytm/radio.log");curl_global_init(CURL_GLOBAL_DEFAULT);state_=L("Preparando radio","Getting the radio ready");load_settings();account_init("/data/vi-ytm/auth.json");
 yt::log::line("Miami YTRadio: HTTP 9201, radio-only, native HTTPS and audio");
 pthread_t game;pthread_create(&game,nullptr,radio_game_run,nullptr);std::thread(player).detach();std::thread(controls,udp).detach();std::thread(announce).detach();std::thread([]{home_app_install(9201);}).detach();
 for(;;){int client=accept(server,nullptr,nullptr);if(client>=0){request(client);close(client);}else wait_ms(50);}
}
