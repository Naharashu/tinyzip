echo "===Test of speed and compression==="
time ./lz77 enwik8 en -C -1 && command ls -lh en
echo ""
time ./lz77 enwik8 en -C -2 && command ls -lh en
echo ""
time ./lz77 enwik8 en -C -3 && command ls -lh en
echo ""
time ./lz77 enwik8 en -C -4 && command ls -lh en
echo ""
time ./lz77 enwik8 en -C -5 && command ls -lh en
echo ""