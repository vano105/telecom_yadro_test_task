#include "workshop.hpp"

#include <cstdio>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        return 1;
    }

    Workshop ws;
    ws.load(argv[1]);
    ws.run();
    return 0;
}