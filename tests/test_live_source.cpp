#include "source.h"
#include <cstdio>
int main(){std::atomic<unsigned>g{1};auto s=source_song({"knS9be1RxvA","test"},g,1);printf("audio bytes %zu error %s\n",s.bytes.size(),s.error.c_str());return s.bytes.empty();}
