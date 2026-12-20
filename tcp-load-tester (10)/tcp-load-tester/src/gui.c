/* GTK3 front end: runs ./loadtest, shows results in a labelled table,
 * and can start/stop the bundled ./testserver. */
#include <gtk/gtk.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Path of a binary that sits next to this executable (build/). */
static char *bin(const char *n) {
    static char b[2][600];
    static int i;
    char *p = g_file_read_link("/proc/self/exe", NULL), *d = g_path_get_dirname(p);
    i ^= 1;
    snprintf(b[i], sizeof b[i], "%s/%s", d, n);
    g_free(p);
    g_free(d);
    return b[i];
}
static GtkWidget *entry[7], *mode, *bar, *status, *start_btn, *stop_btn, *srv_btn, *stall_chk, *chart;
static double lat[4]; /* measured p50, p95, p99, max (ms) */
static double colat;  /* corrected p99 (ms) */
static GSubprocess *proc, *srv;
static int got_error;
static long n_ok, n_done;

static const char *labels[] = {
    "Host", "Port", "Requests", "Concurrency", "Timeout (ms)", "Payload / HTTP path", "Target rate (req/s)"};
static const char *defaults[] = {"127.0.0.1", "8080", "1000", "10", "2000", "", ""};
static const char *flags[] = {"-h", "-p", "-n", "-c", "-t", "-d", "-r"};
static const char *tips[] = {
    "Address of the server to test. 127.0.0.1 means this computer.",
    "Port number of the server (1-65535).",
    "Total number of requests to send (1-1000000).",
    "How many requests are in flight at the same time (1-1000).",
    "A request that takes longer than this counts as a timeout.",
    "echo mode: text to send. http mode: page path such as /index.html. Empty = default.",
    "Optional. Sends requests at a fixed rate and also reports latency corrected for coordinated omission."};

typedef struct {
    const char *key, *label, *unit;
    GtkWidget *val;
} row_t;
static row_t rows[] = {{"success", "Successful requests", ""},
                       {"completed", "Completed requests", ""},
                       {"error_rate_pct", "Error rate", " %"},
                       {"duration_s", "Test duration", " s"},
                       {"requests_per_s", "Speed", " req/s"},
                       {"connect_avg_ms", "Average connect time", " ms"},
                       {"tx_bytes", "Bytes sent", ""},
                       {"rx_bytes", "Bytes received", ""},
                       {"latency_min_ms", "Fastest reply", " ms"},
                       {"latency_avg_ms", "Average reply", " ms"},
                       {"latency_stddev_ms", "Standard deviation", " ms"},
                       {"latency_mean_ci95_ms", "Average reply, 95% confidence +/-", " ms"},
                       {"latency_p50_ms", "Median reply (p50)", " ms"},
                       {"latency_p95_ms", "95% of replies within (p95)", " ms"},
                       {"latency_p99_ms", "99% of replies within (p99)", " ms"},
                       {"latency_max_ms", "Slowest reply", " ms"},
                       {"target_rate", "Target rate", " req/s"},
                       {"co_latency_p50_ms", "Corrected median (p50)", " ms"},
                       {"co_latency_p95_ms", "Corrected p95", " ms"},
                       {"co_latency_p99_ms", "Corrected p99", " ms"},
                       {"co_latency_max_ms", "Corrected slowest", " ms"},
                       {"err_connect", "Connection failures", ""},
                       {"err_timeout", "Timeouts", ""},
                       {"err_io", "Network I/O errors", ""},
                       {"err_response", "Wrong or bad replies", ""}};
#define NROWS ((int)(sizeof rows / sizeof rows[0]))

static void set_status(const char *markup) { gtk_label_set_markup(GTK_LABEL(status), markup); }
static void running(gboolean on) {
    gtk_widget_set_sensitive(start_btn, !on);
    gtk_widget_set_sensitive(stop_btn, on);
}
static void on_line(GObject *src, GAsyncResult *res, gpointer u) {
    GDataInputStream *in = G_DATA_INPUT_STREAM(src);
    char *line = g_data_input_stream_read_line_finish_utf8(in, res, NULL, NULL);
    long done, total;
    (void)u;
    if (!line) { /* tester exited */
        g_object_unref(in);
        g_clear_object(&proc);
        running(FALSE);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), 1);
        if (!got_error)
            set_status(n_done > 0 && n_ok == n_done
                           ? "<span foreground='#1a7f37'><b>Done: all requests succeeded</b></span>"
                           : "<span foreground='#b45309'><b>Finished with failures. See the Errors "
                             "section.</b></span>");
        return;
    }
    char *eq = strchr(line, '=');
    if (sscanf(line, "progress=%ld/%ld", &done, &total) == 2 && total > 0) {
        char t[64];
        snprintf(t, sizeof t, "%ld / %ld requests", done, total);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), (double)done / total);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(bar), t);
    } else if (!strncmp(line, "error:", 6)) {
        char *m = g_markup_printf_escaped("<span foreground='#b91c1c'><b>%s</b></span>", line);
        set_status(m);
        g_free(m);
        got_error = 1;
    } else if (eq) {
        *eq++ = 0;
        for (int i = 0; i < NROWS; i++)
            if (!strcmp(rows[i].key, line)) {
                char t[96];
                snprintf(t, sizeof t, "%s%s", eq, rows[i].unit);
                gtk_label_set_text(GTK_LABEL(rows[i].val), t);
            }
        if (!strcmp(line, "success")) n_ok = atol(eq);
        if (!strcmp(line, "latency_p50_ms")) lat[0] = atof(eq);
        if (!strcmp(line, "latency_p95_ms")) lat[1] = atof(eq);
        if (!strcmp(line, "latency_p99_ms")) lat[2] = atof(eq);
        if (!strcmp(line, "latency_max_ms")) lat[3] = atof(eq);
        if (!strcmp(line, "co_latency_p99_ms")) colat = atof(eq);
        gtk_widget_queue_draw(chart);
        if (!strcmp(line, "completed")) n_done = atol(eq);
        if (!strcmp(line, "interrupted") && *eq == '1')
            set_status("<b>Stopped before finishing (partial results)</b>");
    }
    g_free(line);
    g_data_input_stream_read_line_async(in, G_PRIORITY_DEFAULT, NULL, on_line, NULL);
}
static int in_range(int i, long lo, long hi, const char *name) {
    const char *t = gtk_entry_get_text(GTK_ENTRY(entry[i]));
    char *e;
    long v = strtol(t, &e, 10);
    if (*t && !*e && v >= lo && v <= hi) return 1;
    char *m = g_markup_printf_escaped(
        "<span foreground='#b91c1c'><b>Invalid %s: enter a whole number from %ld to %ld</b></span>", name, lo,
        hi);
    set_status(m);
    g_free(m);
    gtk_widget_grab_focus(entry[i]);
    return 0;
}
static int validate(void) {
    if (!*gtk_entry_get_text(GTK_ENTRY(entry[0]))) {
        set_status("<span foreground='#b91c1c'><b>Invalid host: enter a host name or address</b></span>");
        gtk_widget_grab_focus(entry[0]);
        return 0;
    }
    if (!in_range(1, 1, 65535, "port") || !in_range(2, 1, 1000000, "requests") ||
        !in_range(3, 1, 1000, "concurrency") || !in_range(4, 1, 60000, "timeout"))
        return 0;
    if (*gtk_entry_get_text(GTK_ENTRY(entry[6])) && !in_range(6, 1, 100000, "target rate")) return 0;
    return 1;
}
static gboolean on_draw(GtkWidget *w, cairo_t *cr, gpointer u) {
    (void)u;
    const char *nm[] = {"median (p50)", "p95", "p99", "slowest", "p99 corrected"};
    double v[] = {lat[0], lat[1], lat[2], lat[3], colat}, mx = 0;
    int W = gtk_widget_get_allocated_width(w), n = colat > 0 ? 5 : 4;
    for (int i = 0; i < n; i++)
        if (v[i] > mx) mx = v[i];
    cairo_select_font_face(cr, "sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 12);
    if (mx <= 0) {
        cairo_set_source_rgb(cr, .45, .45, .45);
        cairo_move_to(cr, 8, 40);
        cairo_show_text(cr, "The latency chart appears after a test.");
        return FALSE;
    }
    for (int i = 0; i < n; i++) {
        double y = 6 + i * 26, bw = (W - 200) * v[i] / mx;
        if (bw < 2) bw = 2;
        char t[32];
        snprintf(t, sizeof t, "%.2f ms", v[i]);
        cairo_set_source_rgb(cr, .2, .2, .2);
        cairo_move_to(cr, 8, y + 14);
        cairo_show_text(cr, nm[i]);
        if (i == 4)
            cairo_set_source_rgb(cr, .85, .33, .1);
        else
            cairo_set_source_rgb(cr, .16, .45, .85);
        cairo_rectangle(cr, 110, y, bw, 18);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, .2, .2, .2);
        cairo_move_to(cr, 116 + bw, y + 14);
        cairo_show_text(cr, t);
    }
    return FALSE;
}
static void on_start(GtkButton *b, gpointer u) {
    const char *argv[20];
    int n = 0;
    (void)b;
    (void)u;
    argv[n++] = bin("loadtest");
    if (!validate()) return;
    for (int i = 0; i < 7; i++) {
        const char *v = gtk_entry_get_text(GTK_ENTRY(entry[i]));
        if (i == 6 && !*v) continue; /* target rate is optional */
        argv[n++] = flags[i];
        argv[n++] = v;
    }
    argv[n++] = "-m";
    argv[n++] = gtk_combo_box_get_active_id(GTK_COMBO_BOX(mode));
    argv[n] = NULL;
    for (int i = 0; i < NROWS; i++)
        gtk_label_set_text(GTK_LABEL(rows[i].val), "-");
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), 0);
    gtk_progress_bar_set_text(GTK_PROGRESS_BAR(bar), "");
    got_error = 0;
    n_ok = n_done = 0;
    colat = 0;
    memset(lat, 0, sizeof lat);
    gtk_widget_queue_draw(chart);
    set_status("Running...");
    GError *err = NULL;
    proc = g_subprocess_newv(argv, G_SUBPROCESS_FLAGS_STDOUT_PIPE | G_SUBPROCESS_FLAGS_STDERR_MERGE, &err);
    if (!proc) {
        char *m = g_markup_printf_escaped("<span foreground='#b91c1c'><b>%s</b></span>", err->message);
        set_status(m);
        g_free(m);
        g_error_free(err);
        return;
    }
    running(TRUE);
    g_data_input_stream_read_line_async(g_data_input_stream_new(g_subprocess_get_stdout_pipe(proc)),
                                        G_PRIORITY_DEFAULT, NULL, on_line, NULL);
}
static void on_stop(GtkButton *b, gpointer u) {
    (void)b;
    (void)u;
    if (proc) g_subprocess_send_signal(proc, SIGINT);
}
static void srv_exited(GObject *o, GAsyncResult *r, gpointer u) {
    (void)u;
    if (!g_subprocess_wait_finish(G_SUBPROCESS(o), r, NULL) || srv != G_SUBPROCESS(o)) return;
    g_clear_object(&srv); /* died by itself, e.g. port busy */
    gtk_button_set_label(GTK_BUTTON(srv_btn), "Start server");
    set_status("<span foreground='#b91c1c'><b>Test server stopped. Is the port already in use?</b></span>");
}
static void on_srv(GtkButton *b, gpointer u) {
    (void)u;
    if (srv) {
        GSubprocess *s = srv;
        srv = NULL;
        g_subprocess_force_exit(s);
        g_object_unref(s);
        gtk_button_set_label(b, "Start server");
        set_status("Test server stopped.");
        return;
    }
    const char *port = gtk_entry_get_text(GTK_ENTRY(entry[1]));
    char *end;
    long p = strtol(port, &end, 10);
    if (!*port || *end || p < 1 || p > 65535) {
        set_status("<span foreground='#b91c1c'><b>error: port must be 1-65535</b></span>");
        return;
    }
    int is_http = !strcmp(gtk_combo_box_get_active_id(GTK_COMBO_BOX(mode)), "http");
    const char *m =
        is_http ? "http" : (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(stall_chk)) ? "stall" : "echo");
    const char *argv[] = {bin("testserver"), port, m, NULL};
    GError *err = NULL;
    srv = g_subprocess_newv(argv, G_SUBPROCESS_FLAGS_STDERR_SILENCE, &err);
    if (!srv) {
        set_status("<span foreground='#b91c1c'><b>Cannot start ./testserver (run make first)</b></span>");
        g_error_free(err);
        return;
    }
    g_subprocess_wait_async(srv, NULL, srv_exited, NULL);
    gtk_button_set_label(b, "Stop server");
    char *t = g_strdup_printf("Test server running on port %s (%s mode). Now press Start test.", port, m);
    set_status(t);
    g_free(t);
}
static void on_quit(GtkWidget *w, gpointer u) {
    (void)w;
    (void)u;
    if (proc) g_subprocess_force_exit(proc);
    if (srv) g_subprocess_force_exit(srv);
    gtk_main_quit();
}
int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkCssProvider *css = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css,
                                    "window{background:#f6f7f9;} button{padding:6px 10px;} entry{padding:4px "
                                    "6px;} progressbar trough,progressbar progress{min-height:10px;}",
                                    -1, NULL);
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(), GTK_STYLE_PROVIDER(css),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL), *root = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16),
              *left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8),
              *right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_window_set_title(GTK_WINDOW(win), "TCP Load Tester");
    gtk_window_set_default_size(GTK_WINDOW(win), 1200, 720);
    gtk_container_set_border_width(GTK_CONTAINER(win), 12);
    GtkWidget *intro =
        gtk_label_new("Sends many requests to a server and measures how fast and reliable it is.\n"
                      "1) Start a server (or use the test server)   2) Press Start test   3) Read the "
                      "results.\nHover over a field for help.");
    gtk_label_set_xalign(GTK_LABEL(intro), 0);
    gtk_label_set_line_wrap(GTK_LABEL(intro), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(intro), 46);
    gtk_box_pack_start(GTK_BOX(left), intro, FALSE, FALSE, 0);

    GtkWidget *g = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(g), 6);
    gtk_grid_set_column_spacing(GTK_GRID(g), 8);
    for (int i = 0; i < 7; i++) {
        entry[i] = gtk_entry_new();
        gtk_entry_set_text(GTK_ENTRY(entry[i]), defaults[i]);
        gtk_entry_set_width_chars(GTK_ENTRY(entry[i]), 18);
        gtk_widget_set_tooltip_text(entry[i], tips[i]);
        GtkWidget *l = gtk_label_new(labels[i]);
        gtk_label_set_xalign(GTK_LABEL(l), 0);
        gtk_grid_attach(GTK_GRID(g), l, 0, i, 1, 1);
        gtk_grid_attach(GTK_GRID(g), entry[i], 1, i, 1, 1);
    }
    mode = gtk_combo_box_text_new();
    const char *modes[] = {"echo", "http", "connect"};
    for (int i = 0; i < 3; i++)
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(mode), modes[i], modes[i]);
    gtk_combo_box_set_active(GTK_COMBO_BOX(mode), 0);
    gtk_widget_set_tooltip_text(
        mode, "echo: send text, expect it back. http: GET a page. connect: only test connecting.");
    GtkWidget *ml = gtk_label_new("Mode");
    gtk_label_set_xalign(GTK_LABEL(ml), 0);
    gtk_grid_attach(GTK_GRID(g), ml, 0, 7, 1, 1);
    gtk_grid_attach(GTK_GRID(g), mode, 1, 7, 1, 1);
    gtk_box_pack_start(GTK_BOX(left), g, FALSE, FALSE, 0);

    GtkWidget *btns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    srv_btn = gtk_button_new_with_label("Start server");
    start_btn = gtk_button_new_with_label("Start test");
    stop_btn = gtk_button_new_with_label("Stop");
    gtk_style_context_add_class(gtk_widget_get_style_context(start_btn), "suggested-action");
    gtk_style_context_add_class(gtk_widget_get_style_context(stop_btn), "destructive-action");
    gtk_widget_set_tooltip_text(
        srv_btn, "Runs the bundled demo server on the chosen port, so you have something to test.");
    for (GtkWidget **b = (GtkWidget *[]){srv_btn, start_btn, stop_btn, NULL}; *b; b++) {
        gtk_widget_set_hexpand(*b, TRUE);
        gtk_box_pack_start(GTK_BOX(btns), *b, TRUE, TRUE, 0);
    }
    gtk_box_pack_start(GTK_BOX(left), btns, FALSE, FALSE, 0);
    stall_chk = gtk_check_button_new_with_label("Demo server: 1 s stall");
    gtk_widget_set_tooltip_text(
        stall_chk, "Echo test server pauses for 1 s. Use with a target rate to see coordinated omission.");
    gtk_box_pack_start(GTK_BOX(left), stall_chk, FALSE, FALSE, 0);

    bar = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(bar), TRUE);
    status = gtk_label_new("Ready.");
    gtk_label_set_xalign(GTK_LABEL(status), 0);
    gtk_label_set_line_wrap(GTK_LABEL(status), TRUE);
    gtk_label_set_max_width_chars(GTK_LABEL(status), 60);
    gtk_box_pack_start(GTK_BOX(left), bar, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(left), status, FALSE, FALSE, 0);

    GtkWidget *rg = gtk_grid_new(), *sw = gtk_scrolled_window_new(NULL, NULL);
    gtk_grid_set_row_spacing(GTK_GRID(rg), 4);
    gtk_grid_set_column_spacing(GTK_GRID(rg), 16);
    const char *sec[] = {"Summary", "Speed and traffic", "Reply time",
                         "Corrected latency (only with a target rate)", "Errors"};
    int starts[] = {0, 4, 8, 16, 21}, r = 0, s = 0;
    for (int i = 0; i < NROWS; i++) {
        if (s < 5 && i == starts[s]) {
            char *m = g_markup_printf_escaped("<b>%s</b>", sec[s++]);
            GtkWidget *h = gtk_label_new(NULL);
            gtk_label_set_markup(GTK_LABEL(h), m);
            g_free(m);
            gtk_label_set_xalign(GTK_LABEL(h), 0);
            gtk_widget_set_margin_top(h, r ? 8 : 0);
            gtk_grid_attach(GTK_GRID(rg), h, 0, r++, 2, 1);
        }
        GtkWidget *l = gtk_label_new(rows[i].label);
        gtk_label_set_xalign(GTK_LABEL(l), 0);
        rows[i].val = gtk_label_new("-");
        gtk_label_set_xalign(GTK_LABEL(rows[i].val), 0);
        gtk_label_set_selectable(GTK_LABEL(rows[i].val), TRUE);
        gtk_grid_attach(GTK_GRID(rg), l, 0, r, 1, 1);
        gtk_grid_attach(GTK_GRID(rg), rows[i].val, 1, r++, 1, 1);
    }
    gtk_container_add(GTK_CONTAINER(sw), rg);
    gtk_widget_set_vexpand(sw, TRUE);
    chart = gtk_drawing_area_new();
    gtk_widget_set_size_request(chart, -1, 140);
    g_signal_connect(chart, "draw", G_CALLBACK(on_draw), NULL);
    GtkWidget *ct = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(ct), "<b>Latency overview</b>");
    gtk_label_set_xalign(GTK_LABEL(ct), 0);
    gtk_widget_set_size_request(left, 340, -1);
    gtk_box_pack_start(GTK_BOX(right), ct, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), chart, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(right), sw, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(root), left, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(root), right, TRUE, TRUE, 0);
    gtk_container_add(GTK_CONTAINER(win), root);
    g_signal_connect(srv_btn, "clicked", G_CALLBACK(on_srv), NULL);
    g_signal_connect(start_btn, "clicked", G_CALLBACK(on_start), NULL);
    g_signal_connect(stop_btn, "clicked", G_CALLBACK(on_stop), NULL);
    g_signal_connect(win, "destroy", G_CALLBACK(on_quit), NULL);
    running(FALSE);
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}
