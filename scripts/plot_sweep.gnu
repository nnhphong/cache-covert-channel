# Throughput vs character error rate across the swept settings.
# Each point is labelled with the value of the swept parameter; colour = which
# parameter was varied (others held at the baseline window=10us, streak=3,
# rounds=5, cores 0<->2).
set terminal pngcairo size 1000,620
set output "plots/bandwidth_vs_error.png"
set title "Cache covert channel: throughput vs error rate"
set xlabel "Throughput (characters/s)"
set ylabel "Character error rate (%)"
set grid
set key top right box opaque
set yrange [-0.3:*]

w = 1; s = 2; r = 3; p = 4
plot \
  "results/sweep_plot.dat" using ($3==w?$1:1/0):2 with points pt 7 ps 1.4 lc rgb "#1f77b4" title "probe window (us)", \
  "" using ($3==s?$1:1/0):2 with points pt 7 ps 1.4 lc rgb "#d62728" title "streak length", \
  "" using ($3==r?$1:1/0):2 with points pt 7 ps 1.4 lc rgb "#2ca02c" title "decode rounds", \
  "" using ($3==p?$1:1/0):2 with points pt 7 ps 1.4 lc rgb "#9467bd" title "core placement", \
  "" using 1:2:4 with labels offset 0,1 font ",9" notitle
