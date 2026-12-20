#include "app.h"

static void list_investors(void) {
    Investor *p;
    printf("\n------------------------ ALL ACCOUNTS ------------------------\n");
    printf("%-4s %-9s %-20s %-28s %12s\n", "ID", "ROLE", "NAME", "EMAIL", "CASH");
    for (p = investors; p; p = p->next)
        printf("%-4d %-9s %-20.20s %-28.28s $%11.2f\n", p->id,
               p->role == ROLE_ADMIN ? "admin" : "investor", p->name, p->email, p->cash);
    printf("--------------------------------------------------------------\n");
}

static void update_price(void) {
    char symbol[SYMBOL_LEN];
    Stock *s;
    double price;

    show_stocks();
    read_string("Symbol to update [0 = Back]: ", symbol, sizeof(symbol));
    if (went_back()) return;
    to_upper_str(symbol);
    s = find_stock(symbol);
    if (!s) { printf("Unknown stock symbol.\n"); return; }
    price = read_double("New price:\n(0 = back) $");
    if (went_back()) return;
    if (price <= 0 || price > 1000000.0) {
        printf("Price must be between $0.01 and $1,000,000.00.\n");
        return;
    }
    printf("%s: $%.2f -> $%.2f\n", s->symbol, s->price, price);
    s->price = price;
    save_all_data();
    printf("Price updated.\n");
}

static void add_new_stock(void) {
    char symbol[SYMBOL_LEN], company[COMPANY_LEN];
    double price;
    size_t i;

    read_string("New symbol (letters/digits) [0 = Back]: ", symbol, sizeof(symbol));
    if (went_back()) return;
    to_upper_str(symbol);
    if (!symbol[0]) { printf("Symbol is required.\n"); return; }
    for (i = 0; symbol[i]; i++)
        if (!isalnum((unsigned char)symbol[i])) {
            printf("Symbol may only contain letters and digits.\n");
            return;
        }
    if (find_stock(symbol)) { printf("That symbol already exists.\n"); return; }
    if (stock_count >= MAX_STOCKS) { printf("Stock list is full (%d stocks).\n", MAX_STOCKS); return; }
    read_string("Company name[0 = Back]: ", company, sizeof(company));
    if (went_back()) return;
    if (!company[0] || has_separator(company)) {
        printf("Company name is required and cannot contain '|'.\n");
        return;
    }
    price = read_double("Price:\n(0 = back) $");
    if (went_back()) return;
    if (price <= 0 || price > 1000000.0) {
        printf("Price must be between $0.01 and $1,000,000.00.\n");
        return;
    }
    if (!add_stock(symbol, company, price)) { printf("Could not add stock.\n"); return; }
    save_all_data();
    printf("Added %s (%s) at $%.2f.\n", symbol, company, price);
}

static Investor *ask_for_account(void) {
    Investor *target;
    int id = read_int("Account ID[0 = Back]: ");
    if (went_back()) return NULL;
    target = find_investor_by_id(id);
    if (!target) printf("No account with that ID.\n");
    return target;
}

static void view_investor(void) {
    Investor *target = ask_for_account();
    if (!target) return;
    if (target->role == ROLE_ADMIN) { printf("Admin accounts have no portfolio.\n"); return; }
    printf("\nInvestor: %s (%s)\n", target->name, target->email);
    show_investor_balance(target);
    show_portfolio(target);
    show_transactions(target);
    show_profit_loss(target);
}

static void report_for_investor(void) {
    Investor *target = ask_for_account();
    if (!target) return;
    if (target->role == ROLE_ADMIN) { printf("Admin accounts have no portfolio.\n"); return; }
    generate_report(target);
}

static void reset_password(void) {
    Investor *target = ask_for_account();
    if (!target) return;
    printf("Setting a new password for %s (%s).\n", target->name, target->email);
    set_new_password(target);
}

void admin_menu(Investor *admin) {
    int choice;
    do {
        printf("\n============== ADMIN PANEL ==============\n");
        printf("Logged in as: %s (admin)\n", admin->name);
        printf("1. List all accounts\n");
        printf("2. View stock market\n");
        printf("3. Update a stock price\n");
        printf("4. Add a new stock\n");
        printf("5. View an investor's portfolio and P/L\n");
        printf("6. Generate a report for an investor\n");
        printf("7. Reset an account password\n");
        printf("8. Change my password\n");
        printf("9. Logout\n");
        printf("=========================================\n");
        choice = read_int("Choose an option: ");

        switch (choice) {
            case 1: list_investors(); break;
            case 2: show_stocks(); break;
            case 3: update_price(); break;
            case 4: add_new_stock(); break;
            case 5: view_investor(); break;
            case 6: report_for_investor(); break;
            case 7: reset_password(); break;
            case 8: change_own_password(admin); break;
            case 9: printf("Logged out.\n"); break;
            default: printf("Invalid choice.\n");
        }
        if (choice != 9 && !last_input_was_back()) pause_enter();
    } while (choice != 9);
}
