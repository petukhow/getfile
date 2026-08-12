#include <fstream>

size_t write_callback(char* ptr, size_t size, size_t nmemb, void* data) {
    auto userdata = static_cast<std::ofstream*>(data);
    userdata->write(ptr, size*nmemb);

    return size * nmemb;
}