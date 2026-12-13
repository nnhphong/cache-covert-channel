# Throughput vs character error rate across the swept settings.
set terminal pngcairo size 900,560
set output "plots/bandwidth_vs_error.png"
set title "Cache covert channel: throughput vs error rate"
set xlabel "Throughput (characters/s)"
set ylabel "Character error rate (%)"
set grid
set key off
set yrange [-0.3:*]
plot "results/sweep_plot.dat" using 1:2 with points pt 7 ps 1.3 lc rgb "#1f77b4", \
     "" using 1:2:3 with labels offset 0,1 font ",9"
