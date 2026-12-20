#include "app.h"

Holding *holdings = NULL;

static void append_holding(Holding *n) {
    Holding **pp = &holdings;
    while (*pp) pp = &(*pp)->next;
    n->next = NULL;
    *pp = n;
}

Holding *find_holding(int investor_id, const char *symbol) {
    Holding *p;
    for (p = holdings; p; p = p->next)
        if (p->investor_id == investor_id && strcmp(p->symbol, symbol) == 0) return p;
    return NULL;
}

void show_portfolio(const Investor *user) {
    Holding *p;
    double total = 0;
    int found = 0;
    printf("\n------------ PORTFOLIO: %s ------------\n", user->name);
    printf("%-10s %10s %14s %14s\n", "SYMBOL", "SHARES", "AVG BUY", "MARKET VALUE");
    for (p = holdings; p; p = p->next) {
        Stock *s;
        double value;
        if (p->investor_id != user->id || p->quantity <= 0) continue;
        s = find_stock(p->symbol);
        if (!s) continue;
        value = p->quantity * s->price;
        printf("%-10s %10d $%13.2f $%13.2f\n", p->symbol, p->quantity,
               p->average_price, value);
        total += value;
        found = 1;
    }
    if (!found) printf("No shares owned yet.\n");
    printf("Total market value: $%.2f\n", total);
    printf("------------------------------------------------\n");
}

void buy_stock(Investor *user) {
    char symbol[SYMBOL_LEN];
    int quantity;
    Stock *s;
    Holding *h;
    double total;

    show_stocks();
    read_string("Enter stock symbol[0 = Back]: ", symbol, sizeof(symbol));
    if (went_back()) return;
    to_upper_str(symbol);
    s = find_stock(symbol);
    if (!s) { printf("Unknown stock symbol.\n"); return; }
    quantity = read_int("Number of shares[0 = Back]: ");
    if (went_back()) return;
    if (quantity <= 0) { printf("Quantity must be positive.\n"); return; }
    total = quantity * s->price;
    if (total > user->cash) { printf("Insufficient virtual cash.\n"); return; }

    h = find_holding(user->id, symbol);
    if (!h) {
        h = (Holding *)malloc(sizeof(Holding));
        if (!h) { printf("Memory allocation failed.\n"); return; }
        memset(h, 0, sizeof(*h));
        h->investor_id = user->id;
        copy_str(h->symbol, sizeof(h->symbol), symbol);
        append_holding(h);
    }
    h->average_price = ((h->average_price * h->quantity) + total) / (h->quantity + quantity);
    h->quantity += quantity;
    user->cash -= total;
    add_transaction(user->id, "BUY", symbol, quantity, s->price, 0.0);
    save_all_data();
    printf("Bought %d shares of %s for $%.2f.\n", quantity, symbol, total);
}

void sell_stock(Investor *user) {
    char symbol[SYMBOL_LEN];
    int quantity;
    Stock *s;
    Holding *h;
    double total, realized;

    read_string("Enter stock symbol to sell[0 = Back]: ", symbol, sizeof(symbol));
    if (went_back()) return;
    to_upper_str(symbol);
    s = find_stock(symbol);
    h = find_holding(user->id, symbol);
    if (!s || !h || h->quantity <= 0) { printf("You do not own that stock.\n"); return; }
    quantity = read_int("Number of shares to sell[0 = Back]: ");
    if (went_back()) return;
    if (quantity <= 0 || quantity > h->quantity) {
        printf("Invalid quantity. You currently own %d shares.\n", h->quantity);
        return;
    }
    total = quantity * s->price;
    realized = (s->price - h->average_price) * quantity;   /* locked in NOW, stored in the transaction */
    h->quantity -= quantity;
    if (h->quantity == 0) h->average_price = 0;
    user->cash += total;
    add_transaction(user->id, "SELL", symbol, quantity, s->price, realized);
    save_all_data();
    printf("Sold %d shares of %s for $%.2f. Realized P/L: $%.2f\n",
           quantity, symbol, total, realized);
}

/* ================= text file: data/holdings.txt ================= */

void load_holdings(void) {
    FILE *fp = fopen(HOLDING_FILE, "r");
    char line[LINE_LEN], *f[4];
    int lineno = 0;
    if (!fp) return;

    while (read_data_line(fp, line, sizeof(line), &lineno)) {
        int id, qty;
        double avg;
        Holding *n;
        if (split_fields(line, f, 4) != 4 || !parse_int(f[0], &id) || id <= 0 ||
            !f[1][0] || strlen(f[1]) >= SYMBOL_LEN ||
            !parse_int(f[2], &qty) || qty <= 0 || !parse_double(f[3], &avg) || avg < 0) {
            warn_bad_line(HOLDING_FILE, lineno);
            continue;
        }
        n = (Holding *)malloc(sizeof(Holding));
        if (!n) break;
        memset(n, 0, sizeof(*n));
        n->investor_id = id; n->quantity = qty; n->average_price = avg;
        copy_str(n->symbol, sizeof(n->symbol), f[1]);
        append_holding(n);
    }
    fclose(fp);
}

void save_holdings(void) {
    char tmp[64];
    FILE *fp = open_for_save(HOLDING_FILE, tmp, sizeof(tmp));
    Holding *p;
    if (!fp) { printf("Warning: could not save holdings.\n"); return; }
    fprintf(fp, "# investor_id|symbol|quantity|average_price\n");
    for (p = holdings; p; p = p->next)
        if (p->quantity > 0)
            fprintf(fp, "%d|%s|%d|%.4f\n", p->investor_id, p->symbol, p->quantity, p->average_price);
    if (!commit_save(fp, HOLDING_FILE, tmp)) printf("Warning: could not save holdings.\n");
}
