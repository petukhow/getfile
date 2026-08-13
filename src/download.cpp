#include "curl/curl.h"
#include "curl.h"
#include <curl/easy.h>
#include <fstream>
#include <iostream>
#include <ostream>

static size_t write_callback(char* ptr, size_t size, size_t nmemb, void* data) {
    auto userdata = static_cast<std::ofstream*>(data);
    userdata->write(ptr, size*nmemb);
    if (userdata->fail()) return 1;

    return size * nmemb;
}

static int progress_callback(void* clientp, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow) {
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

bool download(const std::string& url, const std::string& dest, size_t threads, std::string& error) {
    Curl curl;
    char errbuf[CURL_ERROR_SIZE] = {0};
    std::ofstream data(dest, std::ios::binary);
    if (!data.is_open()) {
        error = "error while opening a file.";
        return 0;
    }

    curl_easy_setopt(curl.get(), CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl.get(), CURLOPT_ERRORBUFFER, errbuf);
    curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L); // redirects if an url needs it
    curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "getfile/0.1");
    curl_easy_setopt(curl.get(), CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl.get(), CURLOPT_XFERINFOFUNCTION, progress_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &data);

    CURLcode result = curl_easy_perform(curl.get());
    std::cout << "\n";
    
    if (result == CURLE_OK) {
        return 1;
    }
    else {
        error = errbuf;
        return 0;
    }
}