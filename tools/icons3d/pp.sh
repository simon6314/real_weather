# 人物：角色(0 男 1 女) x 服裝(7 級) x 姿勢(0 平常 6 撐傘)
S=$1; for c in 0 1; do for o in 2 1 11 12 3 4 5 13; do for p in 0 6; do echo $c $o $p; done; done; done | xargs -P4 -L1 bash -c './c $0 $1 $2 '$S' 2>fr/p$0_$1_$2.w >fr/p$0_$1_$2.rgba; convert -size $(sed "s/ /x/" fr/p$0_$1_$2.w) -depth 8 rgba:fr/p$0_$1_$2.rgba fr/p$0_$1_$2.png'
