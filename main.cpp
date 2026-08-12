#include <string>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc == 1) {
        std::cerr << "usage: getfile [url] [subcommand]";
        return 1;
    }

    int threads = 1;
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
            std::cerr << "error: unknown subcommand.";
            return 1;
        }
    }

    return 0;
}