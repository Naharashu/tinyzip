#include "lz77.h"
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>

int main(int argc, char* argv[]) {
    if(argc<4) {
        std::cerr << "Usage: tinyzip inputfile outputfile [OPTIONS]\n";
        return 1;
    }

    std::string argv_3 = argv[3];

    if(argv_3!="-D"&&argv_3!="-C") {
        std::cerr << "Select mode: -D - decompress\n"
        << "-C - compress\n";
        return 1;
    }

    bool compress = argv_3=="-C";

    const std::string input = argv[1];
    const std::string output = argv[2];


    if(compress) { 
        std::ifstream f(input, std::ios::binary);

        std::vector<uint8_t> in;
        
        f.seekg(0, std::ios::end);
        std::size_t size = f.tellg();

        f.seekg(0, std::ios::beg);

        in.resize(size);

        if (!f.read(reinterpret_cast<char*>(in.data()), size)) {
            std::cerr << "Error in reading " << input << '\n';
            return 1;
        }
        lz77::writebin(lz77::compress(in, 4096, 258), output);
    }
    else {
        std::vector<lz77::lz77tok> out;
        lz77::readbin(out, input);
        std::vector<uint8_t> in = lz77::decompress(out);
        std::ofstream f(output, std::ios::binary);
        if (!in.empty()) {
            f.write(reinterpret_cast<const char*>(in.data()), in.size());
        }
    }
    return 0;
}