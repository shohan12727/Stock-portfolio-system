#include "app.h"

/* Fills in every number the P/L screen and the report need. */
static void calculate(const Investor *user, double *market, double *cost,
                      double *unrealized, double *realized) {
    Holding *p;
    Transaction *t;
    *market = *cost = *realized = 0;

    for (p = holdings; p; p = p->next) {
        Stock *s;
        if (p->investor_id != user->id || p->quantity <= 0) continue;
        s = find_stock(p->symbol);
        if (!s) continue;
        *market += p->quantity * s->price;
        *cost += p->quantity * p->average_price;
    }
    *unrealized = *market - *cost;
    for (t = transactions; t; t = t->next)
        if (t->investor_id == user->id && strcmp(t->type, "SELL") == 0)
            *realized += t->realized_pl;           /* exact value saved at sell time */
}

void show_profit_loss(const Investor *user) {
    double market, cost, unrealized, realized, account, net;
    calculate(user, &market, &cost, &unrealized, &realized);
    account = user->cash + market;
    net = account - user->deposited;

    printf("\n--------------- PROFIT / LOSS ---------------\n");
    printf("Cash balance:        $%12.2f\n", user->cash);
    printf("Stock value:         $%12.2f\n", market);
    printf("Account value:       $%12.2f\n", account);
    printf("Money put in:        $%12.2f\n", user->deposited);
    printf("Unrealized P/L:      $%12.2f\n", unrealized);
    printf("Realized P/L:        $%12.2f\n", realized);
    printf("Net P/L:             $%12.2f", net);
    if (user->deposited > 0) printf("  (%+.2f%%)", net / user->deposited * 100.0);
    printf("\n---------------------------------------------\n");
}

void generate_report(const Investor *user) {
    char filename[160], date[32] = "unknown-date", clock_part[16] = "000000";
    FILE *fp;
    Holding *p;
    double market, cost, unrealized, realized, account, net;
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    if (tm_info) {
        strftime(date, sizeof(date), "%Y-%m-%d", tm_info);
        strftime(clock_part, sizeof(clock_part), "%H%M%S", tm_info);
    }
    /* time in the name: two reports on the same day no longer overwrite each other */
    snprintf(filename, sizeof(filename), "data/report_%d_%s_%s.txt", user->id, date, clock_part);
    fp = fopen(filename, "w");
    if (!fp) { printf("Could not create report file.\n"); return; }

    calculate(user, &market, &cost, &unrealized, &realized);
    account = user->cash + market;
    net = account - user->deposited;

    fprintf(fp, "STOCK PORTFOLIO DAILY REPORT\n");
    fprintf(fp, "Investor: %s (ID: %d)\nDate: %s\n\n", user->name, user->id, date);
    fprintf(fp, "Cash balance: $%.2f\n\n", user->cash);
    fprintf(fp, "%-10s %8s %12s %12s %14s %12s\n",
            "SYMBOL", "SHARES", "AVG BUY", "PRICE", "MARKET VALUE", "UNREALIZED");
    for (p = holdings; p; p = p->next) {
        Stock *s;
        if (p->investor_id != user->id || p->quantity <= 0) continue;
        s = find_stock(p->symbol);
        if (!s) continue;
        fprintf(fp, "%-10s %8d $%11.2f $%11.2f $%13.2f $%11.2f\n", p->symbol, p->quantity,
                p->average_price, s->price, p->quantity * s->price,
                (s->price - p->average_price) * p->quantity);
    }
    fprintf(fp, "\nStock market value: $%.2f\n", market);
    fprintf(fp, "Total account value: $%.2f\n", account);
    fprintf(fp, "Money put in: $%.2f\n", user->deposited);
    fprintf(fp, "Unrealized P/L: $%.2f\n", unrealized);
    fprintf(fp, "Realized P/L: $%.2f\n", realized);
    fprintf(fp, "Net P/L: $%.2f", net);
    if (user->deposited > 0) fprintf(fp, " (%+.2f%%)", net / user->deposited * 100.0);
    fprintf(fp, "\n");
    fclose(fp);
    printf("Report generated: %s\n", filename);
}
