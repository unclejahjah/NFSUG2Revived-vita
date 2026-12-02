#ifndef LAUNCHER_NET_H_
#define LAUNCHER_NET_H_

// HTTP(S) downloads with libcurl for the Mods tab; TLS peer and host are verified against a CA file.

#include <atomic>
#include <cstdint>
#include <string>

namespace ug2 { namespace launcher { namespace net {

const int MaxRedirects = 5;

// Network modules and Wi-Fi; plainHttp allows http:// (host tests only).
bool start(const char* caFile, bool plainHttp, std::string* error);
void stop();

enum class Result { Ok, Failed, Cancelled };

// Appends up to limit bytes; *done is base plus offset.
Result download(const std::string& url, const std::string& path, uint64_t* have, uint64_t limit,
                const std::atomic<bool>* abort, uint64_t base, std::atomic<uint64_t>* done, std::string* error);

// A page into memory, at most limit bytes.
Result fetch(const std::string& url, size_t limit, const std::atomic<bool>* abort, std::string* text,
             std::string* error);

}}}

#endif
