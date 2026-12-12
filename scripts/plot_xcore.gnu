# Cross-core hit and miss latency: every sample in measurement order (left),
# and a histogram of both (right), where the overlap is easier to see.
# Usage (from repo root): gnuplot -e "thr=<threshold>" scripts/plot_xcore.gnu
# thr is optional; pass the threshold calibrate_xcore printed to draw it.
set terminal pngcairo size 1400,500
set output "plots/xcore_calibration.png"

dat = "results/xcore_timing.dat"
hitc = "#1f77b4"
missc = "#d62728"
ymax = 600   # a few outliers go far higher; they would squash the plot
bin = 2
binc(x) = bin * floor(x / bin) + bin / 2.0

set multiplot layout 1,2 title "Cross-core Flush+Reload latency"
set grid
set key top right opaque
set style textbox opaque noborder

set title "Per sample"
set xlabel "Sample number"
set ylabel "Latency (TSC cycles)"
set yrange [0:ymax]
if (exists("thr")) {
    set arrow 1 from graph 0, first thr to graph 1, first thr nohead dt 2 lw 2 lc rgb "black"
    set label 1 sprintf("threshold %d", thr) at graph 0.01, first thr offset 0,-0.9 front boxed
}
plot dat using 1:3 with points pt 7 ps 0.1 lc rgb missc notitle, \
     dat using 1:2 with points pt 7 ps 0.1 lc rgb hitc notitle, \
     NaN with points pt 7 ps 1.2 lc rgb missc title "miss", \
     NaN with points pt 7 ps 1.2 lc rgb hitc title "hit"

set title "Histogram"
set xlabel "Latency (TSC cycles)"
set ylabel "Samples (log scale)"
set xrange [0:ymax]
set yrange [1:*]
set logscale y
set style fill transparent solid 0.5 noborder
set boxwidth bin
if (exists("thr")) {
    set arrow 1 from first thr, graph 0 to first thr, graph 1 nohead dt 2 lw 2 lc rgb "black"
    set label 1 sprintf("threshold %d", thr) at first thr, graph 0.95 offset 0.5,0 front boxed
}
plot dat using (binc($2)):(1) smooth frequency with boxes lc rgb hitc title "hit", \
     dat using (binc($3)):(1) smooth frequency with boxes lc rgb missc title "miss"

unset multiplot
