#pragma once
#include <string>
#include <vector>
#include <atomic>
#include <functional>
struct Track{std::string id,title,artist;};
struct Song{Track track;std::vector<unsigned char> bytes;std::string error;};
std::string source_id(const std::string &value,const std::string &key);
// Reads a playlist page by page: page() gets all songs so far after each page (false = stop). Signed in, through the
// account (private playlists too); otherwise anonymously. name = the playlist's title (empty for a single song).
bool source_playlist(const std::string &value,std::string &name,std::string &error,const std::function<bool(const std::vector<Track>&)> &page);
// Songs YouTube answers a search with (at most 20; no live streams or very long videos). Signed in, through the account
// token; anonymously when that fails.
struct Found{std::string id,title,artist,thumb;};
std::vector<Found> source_search(const std::string &query,std::string &error);
Song source_song(const Track &track,const std::atomic<unsigned> &generation,unsigned expected);
