#include <curl/curl.h>
#include <curl/easy.h>

class Curl {
public:
    Curl() {
        curl_ = curl_easy_init();
    }
    ~Curl() {
        if (curl_) curl_easy_cleanup(curl_);
    }

    Curl(const Curl&) = delete;
    Curl& operator=(const Curl&) = delete;

    CURL* get() const { return curl_; }
    
private:
    CURL* curl_ = nullptr;
};