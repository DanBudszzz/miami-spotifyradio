#pragma once
#include <string>
#include <vector>
#include <atomic>
struct Track{std::string id,title,artist;};
struct Song{Track track;std::vector<unsigned char> bytes;std::string error;};
std::string source_id(const std::string &value,const std::string &key);
std::vector<Track> source_playlist(const std::string &value,std::string &error);
Song source_song(const Track &track,const std::atomic<unsigned> &generation,unsigned expected);
