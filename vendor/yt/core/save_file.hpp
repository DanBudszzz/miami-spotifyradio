// vi-ytm: the two file helpers yt/auth.cpp uses from ps5-homebrew-ui's core/save_file (same behaviour, no container).
#pragma once
#include <cstdio>
#include <string>
#include <string_view>
#include <unistd.h>
namespace hui::save {
inline bool read_file(const std::string &path, std::string *data, std::size_t max_bytes = 4u << 20) {
    FILE *f = std::fopen(path.c_str(), "rb"); if (!f) return false;
    data->clear(); char b[4096]; std::size_t n;
    while ((n = std::fread(b, 1, sizeof b, f)) > 0 && data->size() + n <= max_bytes) data->append(b, n);
    std::fclose(f); return true;
}
inline std::string write_atomic(const std::string &path, std::string_view data) {
    const std::string tmp = path + ".tmp";
    FILE *f = std::fopen(tmp.c_str(), "wb"); if (!f) return "open";
    bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    ok = std::fflush(f) == 0 && ok; fsync(fileno(f)); ok = std::fclose(f) == 0 && ok;
    if (!ok) { std::remove(tmp.c_str()); return "write"; }
    if (std::rename(tmp.c_str(), path.c_str())) { std::remove(path.c_str()); if (std::rename(tmp.c_str(), path.c_str())) return "rename"; }
    return {};
}
}
