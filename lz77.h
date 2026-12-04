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

    uint32_t hash4(const uint8_t* data, size_t p) {
        uint32_t v;
        std::memcpy(&v, data + p, 4);
        return (v * 2654435761u) >> 16;
    }

    uint64_t hash8(const uint8_t* data, size_t p) {
        uint64_t v;
        std::memcpy(&v, data + p, 8);
        return (v * 11400714819323198485ull) >> 48;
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

        std::vector<int32_t> head8(1 << 16, -1);   
        std::vector<int32_t> prev8(65536, -1);

        auto insert = [&](std::size_t p) {
            if (p + 4 > data.size()) return;
            std::uint32_t h = hash4(data.data(), p);
            prev[p&0xFFFF] = head[h];
            head[h] = (std::int32_t)p;
        };

        auto insert8 = [&](std::size_t p) {
            if (p + 8 > data.size()) return;
            std::uint64_t h = hash8(data.data(), p);
            prev8[p&0xFFFF] = head8[h];
            head8[h] = (std::int32_t)p;
        };

        while(cursor < data.size()) {

            std::size_t max_len = std::min(look_size, data.size() - cursor);

            std::uint16_t offset = 0;
            uint8_t length = 0;

            const std::uint8_t* base = data.data();
            if(max_len>=8) {
                const std::uint8_t* cur = base + cursor;
                std::int64_t cand = head8[hash8(data.data(), cursor)];
                std::size_t depth = 0;
                std::size_t cur_max_depth = max_depth;

                bool cutted = false;

                while(cand >= 0 && depth < cur_max_depth) {
                    const std::size_t dist = cursor - (std::size_t)cand;
                    if (dist >= winsize) break;

                    if(!cutted&&length>=64) {
                        cur_max_depth = good_depth;
                        cutted = true;
                    }

                    if (base[cand + length] == cur[length] && (length == 0 || base[cand + length - 1] == cur[length - 1])) {
                        std::size_t m = match_len(base + cand, cur, max_len);
                        if (m > length) {
                            length = m;
                            offset = dist;
                            if (m >= max_len) break;
                        }
                    }
                    cand = prev8[cand&0xFFFF];
                    ++depth;
                }
                if (length < 4) length = 0;
            }

            if(max_len>=4 && length < 8) {
                const std::uint8_t* cur = base + cursor;
                std::int32_t cand = head[hash4(data.data(), cursor)];
                std::size_t depth = 0;
                std::size_t cur_max_depth = max_depth;

                bool cutted = false;

                while(cand >= 0 && depth < cur_max_depth) {
                    const std::size_t dist = cursor - (std::size_t)cand;
                    if (dist >= winsize) break;

                    if(!cutted&&length>=64) {
                        cur_max_depth = good_depth;
                        cutted = true;
                    }

                    if (base[cand + length] == cur[length] && (length == 0 || base[cand + length - 1] == cur[length - 1])) {
                        std::size_t m = match_len(base + cand, cur, max_len);
                        if (m > length) {
                            length = m;
                            offset = dist;
                            if (m >= max_len) break;
                        }
                    }
                    cand = prev[cand&0xFFFF];
                    ++depth;
                }
                if (length < 4) length = 0;
                
            }
            std::size_t step;
            if (length >= 4) {
                out.push_back({offset, length, 0});
                step = length;
            } else {
                out.push_back({0, 0, data[cursor]});
                step = 1;
            }
            for (std::size_t k = 0; k < step; ++k) insert(cursor + k); 
            for (std::size_t k = 0; k < step; ++k) insert8(cursor + k); 
            cursor += step;
        }
        return out;
    }

    inline std::vector<uint8_t> decompress(std::vector<lz77tok>& in) {
        std::vector<uint8_t> out;

        for(auto &x : in) {
                if (x.length == 0) { out.push_back(x.next); continue; }
                const i64 start = out.size() - x.offset;
                for(i64 i=0;i<x.length;i++) {
                    uint8_t b = out[start+i];
                    out.push_back(b);
                }
        }
        return out;
    }

    inline void writebin(const std::vector<lz77tok>& in, const std::string& name) {
        std::ofstream f{};
        std::vector<char> iobuf(1 << 16); 
        f.rdbuf()->pubsetbuf(iobuf.data(), iobuf.size()); 
        f.open(name, std::ios::binary);

        uint64_t n = in.size();
        uint8_t hdr[8];
        for (int i = 0; i < 8; i++) hdr[i] = (n >> (8 * i)) & 0xFF;
        f.write(reinterpret_cast<const char*>(hdr), 8);

        for(size_t i=0;i<in.size();) {
            uint8_t grp[1 + 8 * 3]; 
            size_t len = 1;
            grp[0] = 0;
            for (int b = 0; b < 8 && i < in.size(); b++, i++) {
                const auto& t = in[i];
                if (t.length == 0) {
                    grp[len++] = t.next;
                } else {
                    grp[0] |= (1u << b);
                    grp[len++] = t.offset & 0xFF;
                    grp[len++] = t.offset >> 8;
                    grp[len++] = t.length;
                }
            }
            f.write(reinterpret_cast<const char*>(grp), len);
        }
        f.close();
    }

    inline void readbin(std::vector<lz77tok>& out, const std::string& name) {
        std::ifstream f{};
        std::vector<char> iobuf(1 << 16); 
        f.rdbuf()->pubsetbuf(iobuf.data(), iobuf.size()); 
        f.open(name, std::ios::binary);

        uint8_t hdr[8];
        f.read(reinterpret_cast<char*>(hdr), 8);
        uint64_t n = 0;
        for (int i = 0; i < 8; i++) n |= (uint64_t)hdr[i] << (8 * i);
        out.reserve(n);



        lz77tok x;
        while(out.size() < n) {
            int fl = f.get();
            if(fl == EOF) break;
            for(int b = 0; b < 8 && out.size() < n;b++) {
                if(fl & (1 << b)) {
                    uint8_t m[3];
                    f.read(reinterpret_cast<char*>(m), 3);
                    out.push_back({(uint16_t)(m[0] | (m[1] << 8)), m[2], 0});
                } else {
                    int c = f.get();
                    out.push_back({0, 0, (uint8_t)c});
                }
            }
            if(!f) break;
        }
    }

}

#endif