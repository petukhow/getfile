#include "curl/curl.h"
#include "curl.h"
#include <curl/easy.h>
#include <fstream>
#include <iostream>

static size_t write_callback(char* ptr, size_t size, size_t nmemb, void* data) {
    auto userdata = static_cast<std::ofstream*>(data);
    userdata->write(ptr, size*nmemb);
    if (userdata->fail()) return 1;

    return size * nmemb;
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
    curl_easy_setopt(curl.get(), CURLOPT_FOLLOWLOCATION, 1L); // redirect if an url needs it
    curl_easy_setopt(curl.get(), CURLOPT_USERAGENT, "getfile/0.1");
    curl_easy_setopt(curl.get(), CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl.get(), CURLOPT_WRITEDATA, &data);

    CURLcode result = curl_easy_perform(curl.get());
    if (result == CURLE_OK) {
        return 1;
    }
    else {
        error = errbuf;
        return 0;
    }
}