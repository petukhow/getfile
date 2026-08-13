#include <string>
#include <iostream>
#include "download.h"

int main(int argc, char* argv[]) {
    if (argc == 1) {
        std::cerr << "usage: getfile [url] [subcommand]\n";
        return 1;
    }

    size_t threads = 1;
    std::string dest = ".";
    std::string url = argv[1];

    for (int i = 2; i < argc;) {
        std::string arg = argv[i];
        if (arg == "--dest") {
            dest = argv[i+1];
            i += 2;
        }
        else if (arg == "--threads") {
            threads = std::stoi(argv[i+1]);
            i += 2;
        } 
        else {
            std::cerr << "error: unknown subcommand.\n";
            return 1;
        }
    }

    std::string err;
    if (!download(url, dest, threads, err)) {
        std::cerr << "error: " << err << "\n";
        return 1;
    }
    else {
        std::cout << "success.\n";
    }

    return 0;
}