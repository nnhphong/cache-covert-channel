# Hit and miss latency for every sample, in the order they were measured.
# Usage (from repo root): gnuplot -e "thr=<threshold>" scripts/plot_calib.gnu
# thr is optional; pass the threshold calibrate printed to draw it.
set terminal pngcairo size 900,500
set output "plots/calibration.png"
set title "Cache hit vs. miss latency"
set xlabel "Sample number"
set ylabel "Latency (TSC cycles)"
set yrange [0:600]   # a few outliers go far higher; they would squash the plot
set grid
set key top right opaque

if (exists("thr")) {
    set arrow from graph 0, first thr to graph 1, first thr nohead dt 2 lw 2 lc rgb "black"
    set label sprintf("threshold %d", thr) at graph 0.01, first thr offset 0,0.7
}

plot "results/cache_timing.dat" using 1:3 with points pt 7 ps 0.1 lc rgb "#d62728" notitle, \
     "results/cache_timing.dat" using 1:2 with points pt 7 ps 0.1 lc rgb "#1f77b4" notitle, \
     NaN with points pt 7 ps 1.2 lc rgb "#d62728" title "miss", \
     NaN with points pt 7 ps 1.2 lc rgb "#1f77b4" title "hit"
