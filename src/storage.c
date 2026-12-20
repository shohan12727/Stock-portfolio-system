#include <limits.h>
#include "app.h"

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif


void load_all_data(void) {
#ifdef _WIN32
    system("if not exist data mkdir data");
#else
    system("mkdir -p data");
#endif
    load_stocks();
    load_investors();
    load_holdings();
    load_transactions();
}

void save_all_data(void) {
    save_stocks();
    save_investors();
    save_holdings();
    save_transactions();
}

void free_all_data(void) {
    Investor *i;
    Holding *h;
    Transaction *t;
    while (investors)    { i = investors;    investors = investors->next;       free(i); }
    while (holdings)     { h = holdings;     holdings = holdings->next;         free(h); }
    while (transactions) { t = transactions; transactions = transactions->next; free(t); }
}


void quit_on_eof(void) {
    save_all_data();
    free_all_data();
    printf("\nInput closed. Data saved. Goodbye!\n");
    exit(0);
}


int read_data_line(FILE *fp, char *line, size_t size, int *lineno) {
    while (fgets(line, (int)size, fp)) {
        size_t len = strlen(line);
        (*lineno)++;
        if (len && line[len - 1] == '\n') {
            line[--len] = '\0';
        } else if (!feof(fp)) {              /* line longer than the buffer: skip it */
            int c;
            while ((c = getc(fp)) != '\n' && c != EOF) {}
            warn_bad_line("data file", *lineno);
            continue;
        }
        if (len && line[len - 1] == '\r') line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;
        return 1;
    }
    return 0;
}

/* Splits "a|b|c" in place. Returns the number of fields (max + 1 means "too many"). */
int split_fields(char *line, char *fields[], int max) {
    int n = 0;
    char *p = line;
    fields[n++] = p;
    while (*p) {
        if (*p == FIELD_SEP) {
            *p = '\0';
            if (n >= max) return max + 1;
            fields[n++] = p + 1;
        }
        p++;
    }
    return n;
}

int parse_int(const char *s, int *out) {
    char *end;
    long v;
    if (!s[0]) return 0;
    v = strtol(s, &end, 10);
    if (*end != '\0' || v < INT_MIN || v > INT_MAX) return 0;
    *out = (int)v;
    return 1;
}

int parse_double(const char *s, double *out) {
    char *end;
    double v;
    if (!s[0]) return 0;
    v = strtod(s, &end);
    if (*end != '\0' || v != v || v > 1e12 || v < -1e12) return 0;
    *out = v;
    return 1;
}

/* Saving is done in two steps: write "file.tmp", then replace the real file.
   If the program crashes while writing, the old file is still intact. */
FILE *open_for_save(const char *path, char *tmp, size_t tmp_size) {
    snprintf(tmp, tmp_size, "%s.tmp", path);
    return fopen(tmp, "w");
}

int commit_save(FILE *fp, const char *path, const char *tmp) {
    int failed = ferror(fp);
    if (fclose(fp) != 0) failed = 1;
    if (failed) { remove(tmp); return 0; }
#ifdef _WIN32
    remove(path);           /* Windows rename() will not overwrite */
#endif
    return rename(tmp, path) == 0;
}

void warn_bad_line(const char *file, int lineno) {
    printf("Warning: skipped invalid line %d in %s\n", lineno, file);
}

void copy_str(char *dst, size_t size, const char *src) {
    size_t n = strlen(src);
    if (n >= size) n = size - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

void to_upper_str(char *s) {
    for (; *s; s++) *s = (char)toupper((unsigned char)*s);
}

void to_lower_str(char *s) {
    for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

int has_separator(const char *s) {
    return strchr(s, FIELD_SEP) != NULL;
}

/* ================= keyboard input ================= */

/* Typing 0 at any prompt inside an option means "go back".
   (0 is never a valid answer anywhere: not a quantity, price, ID, email, name or password.) */
static int back_flag = 0;

int last_input_was_back(void) {
    return back_flag;
}

int went_back(void) {
    if (back_flag) printf("Cancelled. Going back.\n");
    return back_flag;
}

static void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int read_int(const char *prompt) {
    char line[128], *end;
    long value;
    back_flag = 0;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(line, sizeof(line), stdin)) quit_on_eof();
        value = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (end != line && (*end == '\n' || *end == '\0') && value >= INT_MIN && value <= INT_MAX) {
            back_flag = (value == 0);
            return (int)value;
        }
        printf("Please enter a valid whole number.\n");
    }
}

double read_double(const char *prompt) {
    char line[128], *end;
    double value;
    back_flag = 0;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(line, sizeof(line), stdin)) quit_on_eof();
        value = strtod(line, &end);
        while (*end == ' ' || *end == '\t') end++;
        if (end != line && (*end == '\n' || *end == '\0') &&
            value == value && value <= 1e12 && value >= -1e12) {
            back_flag = (value == 0);
            return value;
        }
        printf("Please enter a valid number.\n");
    }
}

void read_string(const char *prompt, char *out, size_t size) {
    size_t len;
    printf("%s", prompt);
    if (!fgets(out, (int)size, stdin)) quit_on_eof();
    len = strlen(out);
    if (len && out[len - 1] == '\n') out[len - 1] = '\0';
    else clear_input_buffer();
    back_flag = (strcmp(out, "0") == 0);
}

/* Reads a password without showing it on the screen. */
#ifdef _WIN32
void read_password(const char *prompt, char *out, size_t size) {
    size_t n = 0;
    int c;
    printf("%s", prompt);
    fflush(stdout);
    while ((c = _getch()) != '\r' && c != '\n') {
        if (c == 0 || c == 0xE0) { (void)_getch(); continue; }   /* arrow / function keys */
        if (c == 3) { printf("\n"); quit_on_eof(); }             /* Ctrl+C */
        if (c == '\b') { if (n) n--; }
        else if (c >= 32 && n < size - 1) out[n++] = (char)c;
    }
    out[n] = '\0';
    printf("\n");
    back_flag = (strcmp(out, "0") == 0);
}
#else
void read_password(const char *prompt, char *out, size_t size) {
    struct termios old, hidden;
    size_t len;
    int is_tty = isatty(STDIN_FILENO);

    printf("%s", prompt);
    fflush(stdout);
    if (is_tty && tcgetattr(STDIN_FILENO, &old) == 0) {
        hidden = old;
        hidden.c_lflag &= ~(tcflag_t)ECHO;
        tcsetattr(STDIN_FILENO, TCSANOW, &hidden);
        if (!fgets(out, (int)size, stdin)) {
            tcsetattr(STDIN_FILENO, TCSANOW, &old);
            quit_on_eof();
        }
        tcsetattr(STDIN_FILENO, TCSANOW, &old);
        printf("\n");
    } else if (!fgets(out, (int)size, stdin)) {
        quit_on_eof();
    }
    len = strlen(out);
    if (len && out[len - 1] == '\n') out[len - 1] = '\0';
    else clear_input_buffer();
    back_flag = (strcmp(out, "0") == 0);
}
#endif

void pause_enter(void) {
    char line[8];
    printf("\nPress Enter to continue...");
    if (!fgets(line, sizeof(line), stdin)) quit_on_eof();
    if (!strchr(line, '\n')) clear_input_buffer();
}
