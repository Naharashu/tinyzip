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
#include <bit>
#include <emmintrin.h>

namespace lz77 {

    using i64 = std::int64_t;

    struct lz77tok {
        uint16_t offset;
        uint16_t length;
        std::uint8_t next;
    };

    inline uint32_t hash4(const uint8_t* data, size_t p) {
        uint32_t v;
        std::memcpy(&v, data + p, 4);
        return (v * 2654435761u) >> 12;
    }

    inline uint64_t hash8(const uint8_t* data, size_t p) {
        uint64_t v;
        std::memcpy(&v, data + p, 8);
        return (v * 11400714819323198485ull) >> 44;
    }


    inline std::size_t match_len(const std::uint8_t* a, const std::uint8_t* b, std::size_t max) {
        std::size_t m = 0;
        while (m + 16 <= max) {
            __m128i x, y;
            std::memcpy(&x, a + m, sizeof(__m128i));
            std::memcpy(&y, b + m, sizeof(__m128i));
            __m128i cmp = _mm_cmpeq_epi8(x, y);
            int mask = _mm_movemask_epi8(cmp);
            if (mask != 0xFFFF) {
                uint16_t diff = ~static_cast<uint16_t>(mask);
                return m + (std::countr_zero(diff)); 
            } 
            m += 16;
        }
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

    inline std::vector<lz77tok> compress(const std::vector<std::uint8_t>& data, std::size_t winsize, std::size_t look_size, std::size_t max_depth=1024, std::size_t good_depth=64, uint8_t lazy=0) {
        std::vector<lz77tok> out;
        out.reserve(data.size()/4);

        std::size_t cursor = 0;

        std::vector<int64_t> head(1 << 20, -1);   
        std::vector<int64_t> prev(1<<20, -1);

        std::vector<int64_t> head8(1 << 20, -1);   
        std::vector<int64_t> prev8(1<<20, -1);

        auto insert = [&](std::size_t p) {
            if (p + 4 > data.size()) return;
            std::uint64_t h = hash4(data.data(), p);
            prev[p&0xFFFF] = head[h];
            head[h] = (std::int64_t)p;
        };

        auto insert8 = [&](std::size_t p) {
            if (p + 8 > data.size()) return;
            std::uint64_t h = hash8(data.data(), p);
            prev8[p&0xFFFF] = head8[h];
            head8[h] = (std::int64_t)p;
        };

        std::size_t ins = 0; 

        auto insert_to = [&](std::size_t upto) {
            for (; ins < upto; ++ins) { insert(ins); insert8(ins); }
        };

        

        while(cursor < data.size()) {

            

            auto find = [&](size_t pos, size_t mdepth, size_t gdepth) {
                std::size_t max_len = std::min(look_size, data.size() - pos);

                const std::uint8_t* base = data.data();
                lz77tok x{0,0,0};
                if(max_len>=8) {
                    const std::uint8_t* cur = base + pos;
                    std::int64_t cand = head8[hash8(data.data(), pos)];
                    std::size_t depth = 0;
                    std::size_t cur_max_depth = mdepth;

                    bool cutted = false;

                    while(cand >= 0 && depth < cur_max_depth) {
                        if ((std::size_t)cand >= pos) {      
                            cand = prev8[cand & 0xFFFF];  
                            continue;
                        }
                        const std::size_t dist = pos - (std::size_t)cand;
                        if (dist >= winsize) break;

                        if(!cutted&&x.length>=64) {
                            cur_max_depth = gdepth;
                            cutted = true;
                        }

                        if (base[cand + x.length] == cur[x.length] && (x.length == 0 || base[cand + x.length - 1] == cur[x.length - 1])) {
                            std::size_t m = match_len(base + cand, cur, max_len);
                            if (m > x.length) {
                                x.length = m;
                                x.offset = dist;
                                if (m >= max_len) break;
                            }
                        }
                        cand = prev8[cand&0xFFFF];
                        ++depth;
                    }
                    if (x.length < 4) x.length = 0;
                }

                if(max_len>=4 && x.length < 8) {
                    const std::uint8_t* cur = base + pos;
                    std::int64_t cand = head[hash4(data.data(), pos)];
                    std::size_t depth = 0;
                    std::size_t cur_max_depth = mdepth;

                    bool cutted = false;

                    while(cand >= 0 && depth < cur_max_depth) {
                        if ((std::size_t)cand >= pos) {      
                            cand = prev[cand & 0xFFFF];  
                            continue;
                        }
                        const std::size_t dist = pos - (std::size_t)cand;
                        if (dist >= winsize) break;

                        if(!cutted&&x.length>=64) {
                            cur_max_depth = gdepth;
                            cutted = true;
                        }

                        if (base[cand + x.length] == cur[x.length] && (x.length == 0 || base[cand + x.length - 1] == cur[x.length - 1])) {
                            std::size_t m = match_len(base + cand, cur, max_len);
                            if (m > x.length) {
                                x.length = m;
                                x.offset = dist;
                                if (m >= max_len) break;
                            }
                        }
                        cand = prev[cand&0xFFFF];
                        ++depth;
                    }
                    if (x.length < 4) x.length = 0; 
                }
                return x;
            };

            lz77tok t0 = find(cursor, max_depth, good_depth);

            if(t0.length >= 4) {

                if(lazy > 0) {
                    insert_to(cursor+1);

                    lz77tok t1 = find(cursor+1, max_depth/4, good_depth/4);

                    const size_t longer = (t0.length <= 5) ? 1 : 2;

                    if(t1.length >= t0.length + longer) {
                        out.push_back({0, 0, data[cursor]});
                        cursor += 1;
                        continue;
                    }
                }
                if(lazy > 1) {
                    insert_to(cursor+2);
                    const size_t longer = (t0.length <= 5) ? 2 : 3;
                    lz77tok t2 = find(cursor+2, max_depth/4, good_depth/4);
                    if(t2.length >= t0.length + longer) {
                        out.push_back({0, 0, data[cursor]});
                        cursor += 1;
                        continue;
                    }
                }
                out.push_back({t0.offset, t0.length, 0});
                insert_to(cursor + t0.length);
                cursor += t0.length;
            } else {
                insert_to(cursor+1);
                out.push_back({0, 0, data[cursor]});
                cursor += 1;
            }

        }
        return out;
    }

    inline std::vector<uint8_t> decompress(const std::vector<lz77tok>& in) {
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
                    grp[len++] = static_cast<uint8_t>(t.length - 4);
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
                    out.push_back({(uint16_t)(m[0] | (m[1] << 8)), (uint16_t)(m[2] + 4), 0});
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