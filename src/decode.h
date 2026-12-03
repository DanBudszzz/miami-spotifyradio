#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>
#include <functional>
using PcmSink=std::function<bool(const int16_t*,size_t)>;
bool decode_audio(const std::vector<unsigned char>&bytes,const PcmSink &sink,std::string &error);
