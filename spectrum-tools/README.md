# Spectrum Tools

Run `bash ../shared/build.sh spectrum_tools` here. Load spectrum_tools.dylib as spectrum_tools with instance name Spectrum Tools. The installation method for all shared modules is in the top-level README.

Peaks use a threshold above the lower third of visible FFT values. Level is Brown's plotted dB scale and width is an approximate above-threshold span. The guide highlights selected US band segments and central Illinois repeater conventions at the bottom of the plot, independent of the stock band plan. Reference [ARRL band plan](https://www.arrl.org/band-plan/). This is a listening guide only.

Local or UTC marks are projected from stream time and the configured FFT row rate. Drops, pauses, file seeks or speed changes can shift historical labels. The interval increases automatically at low row rates to avoid overlap. Panel settings last for the session.
