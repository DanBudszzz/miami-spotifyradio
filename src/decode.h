#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>
#include <functional>
using PcmSink=std::function<bool(const int16_t*,size_t)>;
/* Blocking read of the container: >0 bytes, 0 end of input, <0 error. */
using PcmRead=std::function<int(uint8_t*,int)>;
using PcmCancel=std::function<bool()>;
bool decode_audio(const std::vector<unsigned char>&bytes,const PcmSink &sink,std::string &error);
/* Decodes while the bytes are still arriving: the read callback may block until more of the file
   is there, so playback starts long before the whole song has been downloaded. */
bool decode_audio_stream(const PcmRead &read,const PcmCancel &cancelled,const PcmSink &sink,std::string &error);
