#ifndef LZ77_H
#define LZ77_H

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <span>
#include <string>
#include <sys/types.h>
#include <vector>

namespace lz77 {

    using i64 = std::int64_t;

    struct lz77tok {
        uint16_t offset;
        uint8_t length;
        std::uint8_t next;
    };

    uint32_t hash3(const uint8_t* data, size_t p) {
        uint32_t v = data[p] | (data[p+1] << 8) | (data[p+2] << 16);
        return (v * 2654435761u) >> 16;
    }

    inline std::size_t match_len(const std::uint8_t* a, const std::uint8_t* b, std::size_t max) {
        std::size_t m = 0;
        while (m + 8 <= max) {
            std::uint64_t x, y;
            std::memcpy(&x, a + m, 8);
            std::memcpy(&y, b + m, 8);
            if (x != y) return m + (std::countr_zero(x ^ y) >> 3);  
            m += 8;
        }
        while (m < max && a[m] == b[m]) m++;
        return m;
    }

    inline std::vector<lz77tok> compress(const std::vector<std::uint8_t>& data, std::size_t winsize, std::size_t look_size, std::size_t max_depth=1024, std::size_t good_depth=64) {
        std::vector<lz77tok> out;
        out.reserve(data.size()/16);

        std::size_t cursor = 0;

        std::vector<int32_t> head(1 << 16, -1);   
        std::vector<int32_t> prev(65536, -1);

        auto insert = [&](std::size_t p) {
            if (p + 3 > data.size()) return;
            std::uint32_t h = hash3(data.data(), p);
            prev[p&0xFFFF] = head[h];
            head[h] = (std::int32_t)p;
        };

        while(cursor < data.size()) {
            std::size_t search_start = cursor > winsize ? cursor - winsize : 0;

            std::size_t max_len = std::min(look_size, data.size() - cursor - 1);

            std::uint16_t offset = 0;
            uint8_t length = 0;

            const i64 win = cursor - search_start;
            const std::uint8_t* base = data.data();
            const std::uint8_t* cur  = base + cursor;

            if(max_len>=3) {
                const std::uint8_t* cur = base + cursor;
                std::int32_t cand = head[hash3(data.data(), cursor)];
                std::size_t depth = 0;

                bool cutted = false;

                while(cand >= 0 && depth < max_depth) {
                    const std::size_t dist = cursor - (std::size_t)cand;
                    if (dist >= winsize) break;

                    if(!cutted&&length>=64) {
                        max_depth = good_depth;
                        cutted = true;
                    }

                    if (base[cand + length] == cur[length]) {
                        std::size_t m = match_len(base + cand, cur, max_len);
                        if (m > length) {
                            length = m;
                            offset = dist;
                            if (m >= look_size) break;
                        }
                    }
                    cand = prev[cand&0xFFFF];
                    ++depth;
                }
                if (length < 3) length = 0;
            }

            uint8_t next = data[cursor+length];

            out.push_back({offset, length, next});

            for (std::size_t k = 0; k <= length; ++k) insert(cursor + k);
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