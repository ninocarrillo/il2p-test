#ifndef SVG_PLOT_H
#define SVG_PLOT_H

int WriteSVGPlot(const char *filename, int arg_count, char *arg_values[],
                 int steps, int run_count, const double *ber,
                 const int *il2p_success, const int *il2p_reject_header,
                 const int *il2p_reject_payload, const int *il2p_reject_crc,
                 const int *il2p_no_detect, const int *il2p_undetected,
                 const int *ax25_success, const int *ax25_no_detect,
                 const int *ax25_undetected);

#endif
