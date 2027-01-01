# 圖示：gcc -O3 -march=native -ffast-math -o c c.c -lm 後 bash ic.sh 200；人物：bash pp.sh 190（再裁切轉成 webp 放到 img/wx、img/wear）
mkdir -p fr; S=$1; seq 0 14 | xargs -P4 -I{} bash -c './c 20 {} 0 '$S' 2>fr/i{}.w >fr/i{}.rgba; convert -size $(sed "s/ /x/" fr/i{}.w) -depth 8 rgba:fr/i{}.rgba fr/i{}.png'
