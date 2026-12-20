#include "app.h"

Transaction *transactions = NULL;

static void append_transaction(Transaction *n) {
    Transaction **pp = &transactions;
    while (*pp) pp = &(*pp)->next;
    n->next = NULL;
    *pp = n;
}

static int next_transaction_id(void) {
    int max_id = 0;
    Transaction *p;
    for (p = transactions; p; p = p->next) if (p->id > max_id) max_id = p->id;
    return max_id + 1;
}

void add_transaction(int investor_id, const char *type, const char *symbol,
                     int quantity, double price, double realized_pl) {
    Transaction *n = (Transaction *)malloc(sizeof(Transaction));
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    if (!n) { printf("Warning: transaction could not be recorded.\n"); return; }
    memset(n, 0, sizeof(*n));
    n->id = next_transaction_id();
    n->investor_id = investor_id;
    copy_str(n->type, sizeof(n->type), type);
    copy_str(n->symbol, sizeof(n->symbol), symbol);
    n->quantity = quantity;
    n->price = price;
    n->total = quantity * price;
    n->realized_pl = realized_pl;
    if (tm_info) strftime(n->timestamp, sizeof(n->timestamp), "%Y-%m-%d %H:%M:%S", tm_info);
    append_transaction(n);
}

void show_transactions(const Investor *user) {
    Transaction *p;
    int found = 0;
    printf("\n------------------------- TRANSACTION HISTORY -------------------------\n");
    printf("%-5s %-6s %-8s %7s %11s %12s %11s  %s\n",
           "ID", "TYPE", "SYMBOL", "SHARES", "PRICE", "TOTAL", "REALIZED", "DATE");
    for (p = transactions; p; p = p->next) {
        if (p->investor_id != user->id) continue;
        printf("%-5d %-6s %-8s %7d $%10.2f $%11.2f ", p->id, p->type, p->symbol,
               p->quantity, p->price, p->total);
        if (strcmp(p->type, "SELL") == 0) printf("$%10.2f", p->realized_pl);
        else printf("%11s", "-");
        printf("  %s\n", p->timestamp);
        found = 1;
    }
    if (!found) printf("No transactions found.\n");
    printf("-----------------------------------------------------------------------\n");
}

/* ================= text file: data/transactions.txt ================= */

void load_transactions(void) {
    FILE *fp = fopen(TRANSACTION_FILE, "r");
    char line[LINE_LEN], *f[9];
    int lineno = 0;
    if (!fp) return;

    while (read_data_line(fp, line, sizeof(line), &lineno)) {
        int id, inv, qty;
        double price, total, pl;
        Transaction *n;
        if (split_fields(line, f, 9) != 9 || !parse_int(f[0], &id) || id <= 0 ||
            !parse_int(f[1], &inv) || inv <= 0 ||
            (strcmp(f[2], "BUY") != 0 && strcmp(f[2], "SELL") != 0) ||
            !f[3][0] || strlen(f[3]) >= SYMBOL_LEN ||
            !parse_int(f[4], &qty) || qty <= 0 ||
            !parse_double(f[5], &price) || !parse_double(f[6], &total) ||
            !parse_double(f[7], &pl) || !f[8][0] || strlen(f[8]) >= sizeof(n->timestamp)) {
            warn_bad_line(TRANSACTION_FILE, lineno);
            continue;
        }
        n = (Transaction *)malloc(sizeof(Transaction));
        if (!n) break;
        memset(n, 0, sizeof(*n));
        n->id = id; n->investor_id = inv; n->quantity = qty;
        n->price = price; n->total = total; n->realized_pl = pl;
        copy_str(n->type, sizeof(n->type), f[2]);
        copy_str(n->symbol, sizeof(n->symbol), f[3]);
        copy_str(n->timestamp, sizeof(n->timestamp), f[8]);
        append_transaction(n);
    }
    fclose(fp);
}

void save_transactions(void) {
    char tmp[64];
    FILE *fp = open_for_save(TRANSACTION_FILE, tmp, sizeof(tmp));
    Transaction *p;
    if (!fp) { printf("Warning: could not save transactions.\n"); return; }
    fprintf(fp, "# id|investor_id|type|symbol|quantity|price|total|realized_pl|timestamp\n");
    for (p = transactions; p; p = p->next)
        fprintf(fp, "%d|%d|%s|%s|%d|%.2f|%.2f|%.2f|%s\n", p->id, p->investor_id, p->type,
                p->symbol, p->quantity, p->price, p->total, p->realized_pl, p->timestamp);
    if (!commit_save(fp, TRANSACTION_FILE, tmp)) printf("Warning: could not save transactions.\n");
}
