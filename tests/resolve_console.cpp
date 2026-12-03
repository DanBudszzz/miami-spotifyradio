#include "yt/innertube.hpp"
#include "yt/http.hpp"
#include "yt/log.hpp"
#include <sys/stat.h>
#include <cstdio>
int main(){mkdir("/data/vi-ytm",0777);yt::log::open("/data/vi-ytm/probe.log");
 auto ping=yt::http::get("https://www.youtube.com/",{},10);yt::log::line("HTTPS probe status=%ld bytes=%zu error=%s",ping.status,ping.body.size(),ping.error.c_str());
 yt::InnerTube y;y.set_timeout(8);std::vector<yt::VideoInfo> vs;std::string e;bool ok=y.player_variants("d7woYjGWs6k",&vs,&e);yt::log::line("resolve ok=%d variants=%zu error=%s",ok,vs.size(),e.c_str());
 for(auto &v:vs){yt::log::line("variant=%s formats=%zu",v.client.c_str(),v.formats.size());for(auto &f:v.formats)if(yt::is_audio_codec(f.codec)&&!f.ciphered){yt::http::Request r;r.url=f.url;r.headers.push_back({"Range","bytes=0-1023"});r.max_bytes=1024;r.timeout_s=8;auto x=yt::http::perform(r);yt::log::line("audio itag=%d HTTP=%ld bytes=%zu error=%s",f.itag,x.status,x.body.size(),x.error.c_str());if(x.http_ok()&&!x.body.empty())return 0;}}
 return 1;}
