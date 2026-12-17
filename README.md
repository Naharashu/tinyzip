# TinyZIP

TinyZIP is tiny compression program that uses LZ77(LZSS) for compressing files. TinyZIP support 5 levels of compression from 1 to 5.

Everything tested on i7-8750H with clang++ -O3 -march=native

## Decompression speed

In avarage ~1.2 seconds for enwik8 - 83.3 MB/s

## Compression speed

Results of compression of enwik8(100 MB)

| Flag | Output Size | Relative Write Time |
| :--- | :--- | :--- |
| `-1` | 58 MB | 3.2 seconds |
| `-2` | 54 MB | 3.2 seconds |
| `-3` | 50 MB | 2.6 seconds |
| `-4` | 45 MB | 6 seconds |
| `-5` | 45 MB | 7.9 seconds |

Results of compression of random data(100 MB)

| Flag | Output Size | Relative Write Time |
| :--- | :--- | :--- |
| `-1` | 113 MB | 5.7 seconds |
| `-2` | 113 MB | 5.9 seconds |
| `-3` | 113 MB | 6.2 seconds |
| `-4` | 113 MB | 6.6 seconds |
| `-5` | 113 MB | 6.7 seconds |

Results of compression of repeting 'abracarabra'(100 MB)

| Flag | Output Size | Relative Write Time |
| :--- | :--- | :--- |
| `-1` | 2 MB | 0.2 seconds |
| `-2` | 2 MB | 0.3 seconds |
| `-3` | 2 MB | 0.2 seconds |
| `-4` | 2 MB | 0.2 seconds |
| `-5` | 2 MB | 0.2 seconds |


# Installation 

1. Clone this repository:

```sh
git clone https://github.com/Naharashu/tinyzip  && cd tinyzip
```

2. Compile one file:

```sh
g++ -O3 -march=native -g0  -std=c++20 main.cpp -o tinyzip
```

3. Copy to /usr/bin

```sh
sudo cp ./tinyzip /usr/bin/tinyzip
```


# Usage 

`tinyzip [INPUT FILE] [OUTPUT FILE] [FLAGS: -C | -D | -N]`

-C - compression mode

-D - Decompression

-N - compression level where `N` is number from 1 to 5