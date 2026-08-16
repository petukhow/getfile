#pragma once
#include <curl/system.h>
#include <fstream>
#include <optional>
#include <string>

struct WriteContext {
    std::fstream* file;
    curl_off_t offset;
};

bool download(const std::string& url, const std::string& dest, size_t threads, std::string& error);