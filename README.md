# TinyZIP

TinyZIP is tiny compression program that uses LZ77(LZSS) for compressing files. TinyZIP support 5 levels of compression from 1 to 5.

Results of compression of enwik8(100 MB)

| Flag | Output Size | Relative Write Time |
| :--- | :--- | :--- |
| `-1` | 63 MB | 1.2 seconds |
| `-2` | 53 MB | 1.5 seconds |
| `-3` | 53 MB (Can be better for repeated text)| 1.6 seconds |
| `-4` | 49 MB | 2.1 seconds |
| `-5` | 46 MB | 3.3 seconds |

Results of compression of random data(100 MB)

| Flag | Output Size | Relative Write Time |
| :--- | :--- | :--- |
| `-1` | 112 MB | 1.3 seconds |
| `-2` | 112 MB | 2 seconds |
| `-3` | 112 MB | 2.1 seconds |
| `-4` | 112 MB | 2.4 seconds |
| `-5` | 112 MB | 3.1 seconds |

Results of compression of repeting 'abracarabra'(100 MB)

| Flag | Output Size | Relative Write Time |
| :--- | :--- | :--- |
| `-1` | 1.2 MB | 0.2 seconds |
| `-2` | 1.2 MB | 0.3 seconds |
| `-3` | 1.2 MB | 0.2 seconds |
| `-4` | 1.2 MB | 0.2 seconds |
| `-5` | 1.2 MB | 0.2 seconds |