#include "download.h"
#include "curl/curl.h"
#include "curl.h"
#include <curl/easy.h>
#include <curl/system.h>
#include <fstream>
#include <ios>
#include <iostream>
#include <mutex>
#include <optional>
#include <ostream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {
    std::mutex write_error;

    std::vector<std::pair<curl_off_t, curl_off_t>> compute_ranges(curl_off_t size, size_t threads) {
        std::vector<std::pair<curl_off_t, curl_off_t>> ranges;
        curl_off_t chunk_size = size / threads;
        for (size_t i = 0; i < threads-1; ++i) {
            std::pair<curl_off_t, curl_off_t> range = {chunk_size*i, chunk_size*(i+1)-1};
            ranges.push_back(range);
        }
        ranges.push_back({chunk_size*(threads-1), size-1});
        return ranges;
    }

    size_t write_callback(char* ptr, size_t size, size_t nmemb, void* data) {
        WriteContext* ctx = static_cast<WriteContext*>(data);
        ctx->file->seekp(ctx->offset);
        ctx->file->write(ptr, size*nmemb);

        if (ctx->file->fail()) return 1;

        ctx->offset += size*nmemb;
        return size*nmemb;
    }

    size_t helper_callback(char* ptr, size_t size, size_t nmemb, void* data) {
        return size*nmemb;
    }

    int progress_callback(void* clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
        const int dltotal_mib = dltotal / (1024*1024);
        if (dltotal <= 0) {
            std::cout << "\r" << dlnow / (1024*1024) << "MiB" << std::flush; 
        } else {
            int dlnow_mib = (int)dlnow / (1024*1024);
            int percent = dlnow * 100 / dltotal;
            int to_fill = percent / 2;
            
            std::string progress = "[-------------------------------------------------]";

            for (size_t i = 1; i < to_fill; ++i) {
                progress[i] = '#';
            }

            std::cout << "\r" << dlnow_mib << " MiB  "
            << progress << " " << percent << "%" << std::flush;
        }
        
        return 0;
    }

    std::optional<std::pair<curl_off_t, bool>> get_file_info(const std::string& url) {
        Curl curl;

        // check file's size
        curl_easy_setopt(curl.get(), CURLOPT_NOBODY, 1L);  // download only headers
        curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
        curl_easy_perform(curl.get());

        curl_off_t content_length;
        curl_easy_getinfo(curl.get(), CURLINFO_CONTENT_LENGTH_DOWNLOAD_T, &content_length);

        // check Ranges support (for multithread downloading)
        curl_easy_setopt(curl.get(), CURLOPT_NOBODY, 0L);
        curl_easy_setopt(curl.get(), CURLOPT_HTTPGET, 1L); 
        curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, helper_callback);

        curl_easy_setopt(curl.get(), CURLOPT_RANGE, "0-99"); 
        CURLcode result = curl_easy_perform(curl.get());

        if (result != CURLE_OK) return std::nullopt;

        long response_code;
        curl_easy_getinfo(curl.get(), CURLINFO_RESPONSE_CODE, &response_code);
        bool info = (response_code == 206);

        return std::make_pair(content_length, info);
    }
} // namespace

bool download_range(const std::string& url, const std::string& dest, curl_off_t start, curl_off_t end, std::string& error) {
    Curl curl;
    char errbuf[CURL_ERROR_SIZE] = {0};

    std::fstream file(dest, std::ios::binary | std::ios::in | std::ios::out);
    WriteContext data {&file, start};
    if (!data.file->is_open()) {
        std::lock_guard<std::mutex> guard(write_error);
        error = "error while opening a file.";
        return 0;
    }

    curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L); // redirects to the next page if an url needs it
    curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "getfile/0.1");
    curl_easy_setopt(curl.get(), CURLOPT_NOPROGRESS, 0L);
    std::string range = ""; range += std::to_string(start); range += '-'; range += std::to_string(end); // construct a range string
    curl_easy_setopt(curl.get(), CURLOPT_RANGE, range.c_str());
    // curl_easy_setopt(curl.get(), CURLOPT_XFERINFOFUNCTION, progress_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &data);

    CURLcode result = curl_easy_perform(curl.get());
    // std::cout << "\n";
    
    if (result == CURLE_OK) {
        return 1;
    }
    else {
        std::lock_guard<std::mutex> guard(write_error);
        error = errbuf;
        return 0;
    }
}

bool download_singlethreaded(const std::string& url, const std::string& dest, std::string& error) {
    Curl curl;
    char errbuf[CURL_ERROR_SIZE] = {0};
    curl_off_t content_length;

    std::fstream file(dest, std::ios::binary | std::ios::in | std::ios::out);
    WriteContext data {&file, 0};
    if (!data.file->is_open()) {
        error = "error while opening a file.";
        return 0;
    }

    curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L); // redirects if an url needs it
    curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "getfile/0.1");
    curl_easy_setopt(curl.get(), CURLOPT_NOPROGRESS, 0L);

    // curl_easy_setopt(curl.get(), CURLOPT_XFERINFOFUNCTION, progress_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &data);

    CURLcode result = curl_easy_perform(curl.get());
    // std::cout << "\n";
    
    if (result == CURLE_OK) {
        return 1;
    }
    else {
        error = errbuf;
        return 0;
    }
}

bool download_multithreaded(const std::string& url, const std::string& dest, size_t threads, curl_off_t size, std::string& error) {
    std::ofstream file(dest, std::ios::binary);
    file.seekp(size-1);

    char zero = '\0';
    file.write(&zero, 1); // get proper file's size

    std::vector<std::pair<curl_off_t, curl_off_t>> ranges = compute_ranges(size, threads);
    std::vector<std::thread> dlthreads;
    for (size_t i = 0; i < threads; ++i) {
        dlthreads.emplace_back(download_range, url, dest, ranges[i].first, ranges[i].second, std::ref(error));
    }
    for (size_t i = 0; i < threads; ++i) {
        dlthreads[i].join();
    }
    if (!error.empty()) {
        return 0;
    }
    return 1;
}

bool download(const std::string &url, const std::string &dest, size_t threads, std::string &error) {
    std::optional<std::pair<curl_off_t, bool>> info = get_file_info(url);
    if (threads > 1 && info.has_value() && info->second) {
        bool success = download_multithreaded(url, dest, threads, info->first, error);
        return success;
    } else {
        bool success = download_singlethreaded(url, dest, error);
        return success;
    }
}

