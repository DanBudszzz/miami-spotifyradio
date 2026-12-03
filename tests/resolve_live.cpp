#include "yt/innertube.hpp"
#include "yt/http.hpp"
#include "yt/log.hpp"
#include <cstdio>
int main(int argc,char**argv){yt::log::open("/tmp/vi-ytm-resolve.log");yt::InnerTube y;y.set_timeout(8);yt::FeedPage page;if(y.playlist("PLy6dPXcgZKmO-xbiT9HGPATFp7uRK5AZm",&page))printf("playlist items %zu\n",page.items.size());else printf("playlist failure %s\n",page.error.c_str());std::vector<yt::VideoInfo> vs;std::string e;
 if(!y.player_variants(argc>1?argv[1]:"d7woYjGWs6k",&vs,&e)){printf("resolve failed: %s\n",e.c_str());return 1;}
 for(auto &v:vs){printf("%s: %s formats %zu\n",v.client.c_str(),v.title.c_str(),v.formats.size());for(auto &f:v.formats)if(yt::is_audio_codec(f.codec)&&!f.ciphered){yt::http::Request r;r.url=f.url;r.headers.push_back({"Range","bytes=0-1023"});r.max_bytes=1024;r.timeout_s=8;auto x=yt::http::perform(r);printf("audio %d HTTP %ld bytes %zu error %s\n",f.itag,x.status,x.body.size(),x.error.c_str());if(x.http_ok()&&!x.body.empty())return 0;}}
 return 2;
}
