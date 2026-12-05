echo "===Test of speed and compression==="
time ./lz77 random.bin en -C -1 && command ls -l --block-size=MB en
echo ""
time ./lz77 random.bin en -C -2 && command ls -l --block-size=MB en
echo ""
time ./lz77 random.bin en -C -3 && command ls -l --block-size=MB en
echo ""
time ./lz77 random.bin en -C -4 && command ls -l --block-size=MB en
echo ""
time ./lz77 random.bin en -C -5 && command ls -l --block-size=MB en
echo ""