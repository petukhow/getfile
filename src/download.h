#pragma once
#include <optional>
#include <string>

std::optional<bool> download(const std::string& url, const std::string& dest, size_t threads, std::string& error);