#include "decode.h"
#include "source.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iterator>
int main(int argc,char**argv){assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::vector<unsigned char>b((std::istreambuf_iterator<char>(f)),{});size_t frames=0;double energy=0;std::string e;bool ok=decode_audio(b,[&](const int16_t*p,size_t n){frames+=n;for(size_t i=0;i<n*2;i++)energy+=std::abs((int)p[i]);return true;},e);assert(ok&&frames>=47900&&frames<=48100&&energy>100000);
 assert(source_id("https://music.youtube.com/playlist?list=PL_abc-123&si=x","list")=="PL_abc-123");assert(source_id("https://evil.test/playlist?list=abc","list").empty());assert(source_id("https://music.youtube.com/watch?v=abcdefghijk","v")=="abcdefghijk");assert(source_id("https://youtu.be/abcdefghijk?x=1","v")=="abcdefghijk");assert(source_id("https://youtube.com.evil.test/playlist?list=abc","list").empty());assert(source_id("bad/../../x","list").empty());
 frames=0;e.clear();assert(!decode_audio(b,[&](const int16_t*,size_t){return false;},e));std::vector<unsigned char>bad{1,2,3};assert(!decode_audio(bad,[&](const int16_t*,size_t){return true;},e));printf("PASS: stereo 48 kHz frames, audio energy, cancellation, invalid audio, URL validation\n");}
