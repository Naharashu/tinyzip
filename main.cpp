#include "lz77.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char* argv[]) {
    if(argc>=2&&strcmp(argv[1], "--help")==0) {
        std::cerr << "Usage: tinyzip inputfile outputfile [OPTIONS]\n";
        std::cerr << "OPTIONS:\n"
        << "-v - print version\n"
        << "-C - compression mode\n"
        << "-D - decompression mode\n"
        << "-N - compression level(where N is number from 1 to 5)\n";
        return 0;
    }

    if(argc>=2&&strcmp(argv[1], "-v")==0) {
        std::cerr << "TinyZIP 0.6\n";
        return 0;
    }

    
    if(argc<4) {
        std::cerr << "Usage: tinyzip inputfile outputfile [OPTIONS]\nType 'tinyzip --help' for more information\n";
        return 1;
    }



    

    bool compress = false;
    bool decompress = false;

    int compress_lvl = 1;
    

    for(int i=3;i<argc;i++) {
        const std::string arg = argv[i];
        if(arg=="-D") decompress = true;
        else if(arg=="-C") compress = true;
        else if(arg.starts_with('-')) {
            std::string n;
            try {
                n = arg.substr(1);
            }
            catch(std::exception &e) {
                std::cerr << e.what() << '\n';
                return 1;
            }
            int lvl = std::stoi(n);

            if(lvl<1||lvl>5) {
                std::cerr << "Accepted levels: 1-5\n";
                return 1;
            }
            compress_lvl = lvl;
        }
    }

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
        int winsize = 8192;
        int look_size = 258;
        size_t m_depth = 256;
        size_t g_depth = 32;
        uint8_t lazy = 0;

        if(compress_lvl==2) {
            winsize = (1 <<  14) - 1;
            m_depth = 512;
            g_depth = 64;
        }  
        else if (compress_lvl==3) {
            winsize = (1 << 15) - 1;
            m_depth = 2048;
            g_depth = 64;
        }
        else if (compress_lvl==4) {
            winsize = (1 << 16) - 1;
            m_depth = 1024;
            g_depth = 256;
            lazy = 1;
        }
        else if (compress_lvl==5) {
            winsize = (1 << 16) - 1;
            m_depth = 4096;
            g_depth = 1024;
            lazy = 2;
        }
        lz77::writebin(lz77::compress(in, winsize, look_size, m_depth, g_depth, lazy), output);
    }
    else if(decompress) {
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