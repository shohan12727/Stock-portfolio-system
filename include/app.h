#ifndef APP_H  //header guards.
#define APP_H  //header guards.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define NAME_LEN 50
#define EMAIL_LEN 100
#define PASSWORD_LEN 64          /* max typed password = 63 characters */
#define MIN_PASSWORD_LEN 6
#define SYMBOL_LEN 16
#define COMPANY_LEN 50
#define MAX_STOCKS 50                   /* size of the stock array */
#define STARTING_CASH 10000.0

#define SALT_BYTES 16
#define SALT_HEX_LEN (SALT_BYTES * 2)   /* 32 hex characters  */
#define HASH_HEX_LEN 64                 /* SHA-256 as hex     */
#define HASH_ROUNDS 10000               /* slows down guessing */

#define FIELD_SEP '|'
#define LINE_LEN 512

#define INVESTOR_FILE    "data/investors.txt"
#define HOLDING_FILE     "data/holdings.txt"
#define TRANSACTION_FILE "data/transactions.txt"
#define STOCK_FILE       "data/stocks.txt"

typedef enum { ROLE_INVESTOR = 0, ROLE_ADMIN = 1 } Role;

typedef struct Investor {
    int id;
    Role role;
    char name[NAME_LEN];
    char email[EMAIL_LEN];
    char salt[SALT_HEX_LEN + 1];        /* random, different for every user */
    char hash[HASH_HEX_LEN + 1];        /* the password itself is NEVER stored */
    double cash;
    double deposited;                   /* starting cash + deposits (money put in) */
    struct Investor *next;
} Investor;

typedef struct Holding {
    int investor_id;
    char symbol[SYMBOL_LEN];
    int quantity;
    double average_price;
    struct Holding *next;
} Holding;

typedef struct Transaction {
    int id;
    int investor_id;
    char type[8];
    char symbol[SYMBOL_LEN];
    int quantity;
    double price;
    double total;
    double realized_pl;                 /* profit/loss locked in by a SELL (0 for BUY) */
    char timestamp[32];
    struct Transaction *next;
} Transaction;

typedef struct {
    char symbol[SYMBOL_LEN];
    char company[COMPANY_LEN];
    double price;
} Stock;

extern Investor *investors;
extern Holding *holdings;
extern Transaction *transactions;
extern Stock stock_list[MAX_STOCKS];   /* array of structures */
extern int stock_count;                /* how many entries are used */

/* ---- sha256.c : hashing ---- */
void sha256(const unsigned char *data, size_t len, unsigned char out[32]);
void generate_salt(char out_hex[SALT_HEX_LEN + 1]);
void hash_password(const char *password, const char *salt_hex, char out_hex[HASH_HEX_LEN + 1]);
int  hashes_equal(const char *a, const char *b);

/* ---- investor.c ---- */
void register_investor(void);
void setup_first_admin(void);
Investor *login_investor(void);
Investor *find_investor_by_id(int id);
void show_investor_balance(const Investor *user);
void deposit_cash(Investor *user);
void change_own_password(Investor *user);
void set_new_password(Investor *target);
void load_investors(void);
void save_investors(void);

/* ---- stock.c ---- */
void show_stocks(void);
Stock *find_stock(const char *symbol);
Stock *add_stock(const char *symbol, const char *company, double price);
void load_stocks(void);
void save_stocks(void);

/* ---- portfolio.c ---- */
Holding *find_holding(int investor_id, const char *symbol);
void show_portfolio(const Investor *user);
void buy_stock(Investor *user);
void sell_stock(Investor *user);
void load_holdings(void);
void save_holdings(void);

/* ---- transaction.c ---- */
void add_transaction(int investor_id, const char *type, const char *symbol,
                     int quantity, double price, double realized_pl);
void show_transactions(const Investor *user);
void load_transactions(void);
void save_transactions(void);

/* ---- report.c ---- */
void show_profit_loss(const Investor *user);
void generate_report(const Investor *user);

/* ---- admin.c ---- */
void admin_menu(Investor *admin);

/* ---- storage.c : files + input helpers ---- */
void load_all_data(void);
void save_all_data(void);
void free_all_data(void);
void quit_on_eof(void);

int  read_data_line(FILE *fp, char *line, size_t size, int *lineno);
int  split_fields(char *line, char *fields[], int max);
int  parse_int(const char *s, int *out);
int  parse_double(const char *s, double *out);
FILE *open_for_save(const char *path, char *tmp, size_t tmp_size);
int  commit_save(FILE *fp, const char *path, const char *tmp);
void warn_bad_line(const char *file, int lineno);
void copy_str(char *dst, size_t size, const char *src);
void to_upper_str(char *s);
void to_lower_str(char *s);
int  has_separator(const char *s);

int read_int(const char *prompt);
double read_double(const char *prompt);
void read_string(const char *prompt, char *out, size_t size);
void read_password(const char *prompt, char *out, size_t size);
void pause_enter(void);
int  went_back(void);              /* 1 (and prints a message) if the last input was 0 = back */
int  last_input_was_back(void);    /* same check, but prints nothing */

#endif // header guards
