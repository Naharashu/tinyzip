#ifndef LZ77_H
#define LZ77_H

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <span>
#include <string>
#include <sys/types.h>
#include <vector>

namespace lz77 {

    using i64 = std::int64_t;

    struct lz77tok {
        int offset;
        int length;
        std::uint8_t next;
    };

    inline std::vector<lz77tok> compress(std::vector<std::uint8_t>& data, std::size_t winsize, std::size_t look_size) {
        std::vector<lz77tok> out;
        out.reserve(data.size()/16);

        std::size_t cursor = 0;

        while(cursor < data.size()) {
            std::size_t search_start = cursor > winsize ? cursor - winsize : 0;

            std::span<uint8_t> buffer = std::span(data).subspan(search_start, cursor - search_start);

            std::size_t max_len = std::min(look_size, data.size() - cursor - 1);

            i64 offset = 0;
            i64 length = 0;

            for(i64 i=0;i<buffer.size();i++) {
                if(length==max_len) break;
                if (data[search_start + i + length] != data[cursor + length]) continue;
                i64 match = 0;

                while(match<max_len && data[search_start+i+match] == data[cursor+match]) match++;

                if(match>length) {
                    length = match;
                    offset = cursor - (search_start + i);
                }
            }


            uint8_t next = data[cursor+length];

            out.push_back({offset, length, next});

            cursor += length + 1;
        }
        return out;
    }

    inline std::vector<uint8_t> decompress(std::vector<lz77tok>& in) {
        std::vector<uint8_t> out;

        for(auto &x : in) {
                const i64 start = out.size() - x.offset;
                for(i64 i=0;i<x.length;i++) out.push_back(out[start+i]);
                out.push_back(x.next);
        }
        return out;
    }

    inline void writebin(const std::vector<lz77tok>& in, const std::string& name) {
        std::ofstream f(name, std::ios::binary);

        for(auto& x : in) {
            f.write(reinterpret_cast<const char*>(&x.offset), sizeof(x.offset));
            f.write(reinterpret_cast<const char*>(&x.length), sizeof(x.length));
            f.write(reinterpret_cast<const char*>(&x.next), sizeof(x.next));
        }
    }

    inline void readbin(std::vector<lz77tok>& out, const std::string& name) {
        std::ifstream f(name, std::ios::binary);

        lz77tok x;
        while(f.read(reinterpret_cast<char*>(&x.offset), sizeof(x.offset)) &&
            f.read(reinterpret_cast<char*>(&x.length), sizeof(x.length)) &&
            f.read(reinterpret_cast<char*>(&x.next), sizeof(x.next))) {
            out.push_back(x);
        }
    }

}

#endif