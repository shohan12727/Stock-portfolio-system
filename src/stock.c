#include "app.h"

/* The stock market is a fixed-size ARRAY of structures. */
Stock stock_list[MAX_STOCKS];
int stock_count = 0;

/* Used only the first time, to create data/stocks.txt. After that the admin edits prices. */
static const Stock default_stocks[] = {
    {"AAPL",  "Apple Inc.",      225.50},
    {"MSFT",  "Microsoft Corp.", 415.20},
    {"GOOGL", "Alphabet Inc.",   185.75},
    {"AMZN",  "Amazon.com Inc.", 215.30},
    {"NVDA",  "NVIDIA Corp.",    142.80},
    {"TSLA",  "Tesla Inc.",      330.10}
};

/* Searches the array by symbol. Returns a pointer to the stock, or NULL. */
Stock *find_stock(const char *symbol) {
    int i;
    for (i = 0; i < stock_count; i++)
        if (strcmp(stock_list[i].symbol, symbol) == 0) return &stock_list[i];
    return NULL;
}

/* Adds a stock in the next free array slot. Returns NULL if it exists or the array is full. */
Stock *add_stock(const char *symbol, const char *company, double price) {
    Stock *s;
    if (stock_count >= MAX_STOCKS || find_stock(symbol)) return NULL;
    s = &stock_list[stock_count++];
    copy_str(s->symbol, sizeof(s->symbol), symbol);
    copy_str(s->company, sizeof(s->company), company);
    s->price = price;
    return s;
}

void show_stocks(void) {
    int i;
    printf("\n--------------- STOCK MARKET ---------------\n");
    printf("%-10s %-25s %12s\n", "SYMBOL", "COMPANY", "PRICE");
    for (i = 0; i < stock_count; i++)
        printf("%-10s %-25s $%11.2f\n", stock_list[i].symbol,
               stock_list[i].company, stock_list[i].price);
    printf("--------------------------------------------\n");
}

void load_stocks(void) {
    FILE *fp = fopen(STOCK_FILE, "r");
    char line[LINE_LEN], *f[3];
    int lineno = 0;

    if (!fp) {                              /* first run: create the file from the defaults */
        int i, n = (int)(sizeof(default_stocks) / sizeof(default_stocks[0]));
        for (i = 0; i < n; i++)
            add_stock(default_stocks[i].symbol, default_stocks[i].company, default_stocks[i].price);
        save_stocks();
        return;
    }
    while (read_data_line(fp, line, sizeof(line), &lineno)) {
        double price;
        if (split_fields(line, f, 3) != 3 || !f[0][0] || strlen(f[0]) >= SYMBOL_LEN ||
            !f[1][0] || strlen(f[1]) >= COMPANY_LEN || !parse_double(f[2], &price) || price <= 0) {
            warn_bad_line(STOCK_FILE, lineno);
            continue;
        }
        if (!add_stock(f[0], f[1], price)) warn_bad_line(STOCK_FILE, lineno);
    }
    fclose(fp);
}

void save_stocks(void) {
    char tmp[64];
    FILE *fp = open_for_save(STOCK_FILE, tmp, sizeof(tmp));
    int i;
    if (!fp) { printf("Warning: could not save stocks.\n"); return; }
    fprintf(fp, "# symbol|company|price\n");
    for (i = 0; i < stock_count; i++)
        fprintf(fp, "%s|%s|%.2f\n", stock_list[i].symbol, stock_list[i].company, stock_list[i].price);
    if (!commit_save(fp, STOCK_FILE, tmp)) printf("Warning: could not save stocks.\n");
}
