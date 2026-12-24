#include <math.h>
#include <stdio.h>

#define SVG_WIDTH 1000
#define SVG_HEIGHT 760
#define PLOT_LEFT 105
#define PLOT_TOP 160
#define PLOT_WIDTH 820
#define PLOT_HEIGHT 450

typedef struct {
	const char *label;
	const char *color;
	const int *values;
} PlotSeries;

static void WriteEscaped(FILE *file, const char *text) {
	for (; *text; text++) {
		switch (*text) {
		case '&':
			fputs("&amp;", file);
			break;
		case '<':
			fputs("&lt;", file);
			break;
		case '>':
			fputs("&gt;", file);
			break;
		case '"':
			fputs("&quot;", file);
			break;
		case '\'':
			fputs("&apos;", file);
			break;
		default:
			fputc(*text, file);
		}
	}
}

static double MapX(double value, double min_log, double max_log) {
	return PLOT_LEFT + (log10(value) - min_log) / (max_log - min_log) * PLOT_WIDTH;
}

static double MapY(double value, double max_log) {
	return PLOT_TOP + PLOT_HEIGHT - log10(value) / max_log * PLOT_HEIGHT;
}

static void WriteSeries(FILE *file, const PlotSeries *series, int steps,
                        const double *ber, double min_log, double max_log,
                        double y_max_log) {
	int drawing_segment = 0;
	fprintf(file, "<path fill=\"none\" stroke=\"%s\" stroke-width=\"2\" d=\"",
	        series->color);
	for (int i = 0; i < steps; i++) {
		if (series->values[i] <= 0) {
			drawing_segment = 0;
			continue;
		}
		double x = MapX(ber[i], min_log, max_log);
		double y = MapY(series->values[i], y_max_log);
		fprintf(file, "%c %.2f %.2f ", drawing_segment ? 'L' : 'M', x, y);
		drawing_segment = 1;
	}
	fputs("\"/>\n", file);

	for (int i = 0; i < steps; i++) {
		if (series->values[i] <= 0)
			continue;
		fprintf(file,
		        "<circle cx=\"%.2f\" cy=\"%.2f\" r=\"3.5\" fill=\"%s\"/>\n",
		        MapX(ber[i], min_log, max_log),
		        MapY(series->values[i], y_max_log), series->color);
	}
}

static void WriteLegend(FILE *file, const PlotSeries *series, int count) {
	const int columns = 3;
	for (int i = 0; i < count; i++) {
		int column = i % columns;
		int row = i / columns;
		int x = 105 + column * 280;
		int y = 682 + row * 24;
		fprintf(file,
		        "<line x1=\"%d\" y1=\"%d\" x2=\"%d\" y2=\"%d\" "
		        "stroke=\"%s\" stroke-width=\"3\"/>\n",
		        x, y - 4, x + 24, y - 4, series[i].color);
		fprintf(file, "<text x=\"%d\" y=\"%d\" class=\"legend\">",
		        x + 32, y);
		WriteEscaped(file, series[i].label);
		fputs("</text>\n", file);
	}
}

int WriteSVGPlot(const char *filename, int arg_count, char *arg_values[],
                 int steps, int run_count, const double *ber,
                 const int *il2p_success, const int *il2p_reject_header,
                 const int *il2p_reject_payload, const int *il2p_reject_crc,
                 const int *il2p_no_detect, const int *il2p_undetected,
                 const int *ax25_success, const int *ax25_no_detect,
                 const int *ax25_undetected) {
	FILE *file = fopen(filename, "w");
	if (file == NULL)
		return -1;

	PlotSeries series[] = {
		{"IL2P success", "#147d64", il2p_success},
		{"IL2P header reject", "#d62728", il2p_reject_header},
		{"IL2P payload reject", "#ff7f0e", il2p_reject_payload},
		{"IL2P CRC reject", "#9467bd", il2p_reject_crc},
		{"IL2P no detection", "#1f77b4", il2p_no_detect},
		{"IL2P false", "#8c564b", il2p_undetected},
		{"AX.25 success", "#2ca02c", ax25_success},
		{"AX.25 no detection", "#17becf", ax25_no_detect},
		{"AX.25 false", "#e377c2", ax25_undetected},
	};
	const int series_count = (int)(sizeof(series) / sizeof(series[0]));
	double min_log = log10(ber[0]);
	double max_log = log10(ber[steps - 1]);
	double y_max_log = log10((double)(run_count > 10 ? run_count : 10));

	fprintf(file,
	        "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
	        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" "
	        "height=\"%d\" viewBox=\"0 0 %d %d\">\n"
	        "<title>IL2P and AX.25 error simulation results</title>\n"
	        "<style>text{font-family:Arial,sans-serif;fill:#222}"
	        ".title{font-size:22px;font-weight:bold}"
	        ".subtitle{font-size:13px}.tick{font-size:11px}"
	        ".legend{font-size:12px}</style>\n"
	        "<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n",
	        SVG_WIDTH, SVG_HEIGHT, SVG_WIDTH, SVG_HEIGHT);

	fputs("<text x=\"105\" y=\"35\" class=\"title\">IL2P and AX.25 "
	      "simulation results</text>\n<text x=\"105\" y=\"62\" "
	      "class=\"subtitle\">Command: ", file);
	for (int i = 0; i < arg_count; i++) {
		if (i > 0)
			fputc(' ', file);
		WriteEscaped(file, arg_values[i]);
	}
	fputs("</text>\n<metadata><simulation-command>", file);
	for (int i = 0; i < arg_count; i++) {
		if (i > 0)
			fputc(' ', file);
		WriteEscaped(file, arg_values[i]);
	}
	fputs("</simulation-command></metadata>\n", file);

	fputs("<text x=\"105\" y=\"88\" class=\"subtitle\">Header restriction: ",
	      file);
	if (arg_count > 1)
		WriteEscaped(file, arg_values[1]);
	fputs(" | Sync tolerance: ", file);
	if (arg_count > 2)
		WriteEscaped(file, arg_values[2]);
	fputs(" | Payload bytes: ", file);
	if (arg_count > 3)
		WriteEscaped(file, arg_values[3]);
	fprintf(file, " | BER range: %.3e to %.3e | Steps: %d | Runs/step: %d | Seed: ",
	        ber[0], ber[steps - 1], steps, run_count);
	if (arg_count > 8)
		WriteEscaped(file, arg_values[8]);
	fputs("</text>\n", file);

	for (int exponent = (int)ceil(min_log); exponent <= (int)floor(max_log);
	     exponent++) {
		double value = pow(10.0, exponent);
		double x = MapX(value, min_log, max_log);
		fprintf(file,
		        "<line x1=\"%.2f\" y1=\"%d\" x2=\"%.2f\" y2=\"%d\" "
		        "stroke=\"#ddd\"/>\n",
		        x, PLOT_TOP, x, PLOT_TOP + PLOT_HEIGHT);
		if (fabs(value - ber[0]) > ber[0] * 1e-12 &&
		    fabs(value - ber[steps - 1]) > ber[steps - 1] * 1e-12)
			fprintf(file,
			        "<text x=\"%.2f\" y=\"%d\" text-anchor=\"middle\" "
			        "class=\"tick\">1e%d</text>\n",
			        x, PLOT_TOP + PLOT_HEIGHT + 20, exponent);
	}
	fprintf(file,
	        "<text x=\"%d\" y=\"%d\" class=\"tick\">%.3e</text>"
	        "<text x=\"%d\" y=\"%d\" text-anchor=\"end\" "
	        "class=\"tick\">%.3e</text>\n",
	        PLOT_LEFT, PLOT_TOP + PLOT_HEIGHT + 20, ber[0],
	        PLOT_LEFT + PLOT_WIDTH, PLOT_TOP + PLOT_HEIGHT + 20,
	        ber[steps - 1]);
	for (int exponent = 0; exponent <= (int)floor(y_max_log); exponent++) {
		double value = pow(10.0, exponent);
		double y = MapY(value, y_max_log);
		fprintf(file,
		        "<line x1=\"%d\" y1=\"%.2f\" x2=\"%d\" y2=\"%.2f\" "
		        "stroke=\"#ddd\"/><text x=\"%d\" y=\"%.2f\" "
		        "text-anchor=\"end\" class=\"tick\">1e%d</text>\n",
		        PLOT_LEFT, y, PLOT_LEFT + PLOT_WIDTH, y,
		        PLOT_LEFT - 12, y + 4, exponent);
	}
	fprintf(file,
	        "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"%d\" "
	        "fill=\"none\" stroke=\"#555\"/>\n",
	        PLOT_LEFT, PLOT_TOP, PLOT_WIDTH, PLOT_HEIGHT);
	for (int i = 0; i < series_count; i++)
		WriteSeries(file, &series[i], steps, ber, min_log, max_log, y_max_log);
	fprintf(file,
	        "<text x=\"%d\" y=\"%d\" text-anchor=\"middle\" "
	        "class=\"subtitle\">Target bit error rate (log scale)</text>\n"
	        "<text x=\"28\" y=\"%d\" text-anchor=\"middle\" "
	        "transform=\"rotate(-90 28 %d)\" class=\"subtitle\">Trials "
	        "(log scale; zero counts are omitted)</text>\n",
	        PLOT_LEFT + PLOT_WIDTH / 2, PLOT_TOP + PLOT_HEIGHT + 43,
	        PLOT_TOP + PLOT_HEIGHT / 2, PLOT_TOP + PLOT_HEIGHT / 2);
	WriteLegend(file, series, series_count);
	fputs("</svg>\n", file);

	if (fclose(file) != 0)
		return -1;
	return 0;
}
