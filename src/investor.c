#include "app.h"

Investor *investors = NULL;

static const char *role_name(Role r) {
    return r == ROLE_ADMIN ? "admin" : "investor";
}

static void append_investor(Investor *n) {
    Investor **pp = &investors;
    while (*pp) pp = &(*pp)->next;     /* add at the END so the file order never changes */
    n->next = NULL;
    *pp = n;
}

static int next_investor_id(void) {
    int max_id = 0;
    Investor *p;
    for (p = investors; p; p = p->next) if (p->id > max_id) max_id = p->id;
    return max_id + 1;
}

static Investor *find_by_email(const char *email) {
    Investor *p;
    for (p = investors; p; p = p->next)
        if (strcmp(p->email, email) == 0) return p;
    return NULL;
}

Investor *find_investor_by_id(int id) {
    Investor *p;
    for (p = investors; p; p = p->next) if (p->id == id) return p;
    return NULL;
}

static int valid_email(const char *e) {
    const char *at = strchr(e, '@');
    return at && at != e && strchr(at, '.') && !strchr(e, ' ') && at[1] != '.';
}

/* Asks for a new password twice. Returns 1 on success, or 0 when back is enabled and
   the person chooses it. */
static int read_new_password(char *out, size_t size, int show_back) {
    char again[PASSWORD_LEN];
    for (;;) {
        read_password(show_back ? "Password[0 = Back]: " : "Password: ", out, size);
        if (show_back && last_input_was_back()) return 0;
        if (strlen(out) < MIN_PASSWORD_LEN) {
            printf("Password must be at least %d characters.\n", MIN_PASSWORD_LEN);
            continue;
        }
        read_password(show_back ? "Confirm password[0 = Back]: " : "Confirm password: ", again, sizeof(again));
        if (show_back && last_input_was_back()) continue;
        if (strcmp(out, again) != 0) {
            printf("Passwords do not match.\n");
            continue;
        }
        memset(again, 0, sizeof(again));
        return 1;
    }
}

static Investor *create_account(Role role, const char *name, const char *email,
                                const char *password) {
    Investor *n = (Investor *)malloc(sizeof(Investor));
    if (!n) { printf("Memory allocation failed.\n"); return NULL; }
    memset(n, 0, sizeof(*n));
    n->id = next_investor_id();
    n->role = role;
    copy_str(n->name, sizeof(n->name), name);
    copy_str(n->email, sizeof(n->email), email);
    generate_salt(n->salt);
    hash_password(password, n->salt, n->hash);
    n->cash = (role == ROLE_INVESTOR) ? STARTING_CASH : 0.0;
    n->deposited = n->cash;
    append_investor(n);
    return n;
}

/* Shared by registration and first-admin setup. Returns the new account or NULL.
   0 = back: goes to the previous field (name -> menu). The first admin cannot leave. */
static Investor *ask_and_create(Role role) {
    char name[NAME_LEN] = "", email[EMAIL_LEN] = "", password[PASSWORD_LEN];
    int step = 0;

    while (step < 3) {
        if (step == 0) {
            read_string("Full name: ", name, sizeof(name));
            if (!name[0] || strcmp(name, "0") == 0) { printf("Name is required.\n"); continue; }
            if (has_separator(name)) { printf("The '|' character is not allowed.\n"); continue; }
            step = 1;
        } else if (step == 1) {
            read_string("Email: ", email, sizeof(email));
            to_lower_str(email);
            if (!email[0]) { printf("Email is required.\n"); continue; }
            if (has_separator(email)) { printf("The '|' character is not allowed.\n"); continue; }
            if (!valid_email(email)) { printf("Please enter a valid email address.\n"); continue; }
            if (find_by_email(email)) { printf("An account with that email already exists.\n"); continue; }
            step = 2;
        } else {
            if (!read_new_password(password, sizeof(password), 0)) { step = 1; continue; }
            step = 3;
        }
    }

    {
        Investor *n = create_account(role, name, email, password);
        memset(password, 0, sizeof(password));
        return n;
    }
}

void register_investor(void) {
    Investor *n = ask_and_create(ROLE_INVESTOR);
    if (!n) return;
    save_all_data();
    printf("Registration successful. Investor ID: %d\n", n->id);
    printf("Starting virtual cash: $%.2f\n", n->cash);
}

/* On the very first run there is no admin yet: create one (no default password in the code). */
void setup_first_admin(void) {
    Investor *p;
    for (p = investors; p; p = p->next) if (p->role == ROLE_ADMIN) return;

    printf("\nFirst run: no admin account exists yet. Create the admin account.\n");
    for (;;) {
        Investor *n = ask_and_create(ROLE_ADMIN);
        if (n) {
            save_all_data();
            printf("Admin account created (ID: %d).\n", n->id);
            return;
        }
        printf("Let's try again.\n\n");
    }
}

Investor *login_investor(void) {
    char email[EMAIL_LEN], password[PASSWORD_LEN], hash[HASH_HEX_LEN + 1];
    Investor *p;
    static const char dummy_salt[SALT_HEX_LEN + 1] = "00000000000000000000000000000000";

    read_string("Email: ", email, sizeof(email));
    to_lower_str(email);
    read_password("Password: ", password, sizeof(password));

    p = find_by_email(email);
    /* hash even for unknown emails so the answer takes the same time */
    hash_password(password, p ? p->salt : dummy_salt, hash);
    memset(password, 0, sizeof(password));

    if (p && hashes_equal(hash, p->hash)) {
        printf("Welcome, %s!\n", p->name);
        return p;
    }
    printf("Invalid email or password.\n");
    return NULL;
}

void show_investor_balance(const Investor *user) {
    printf("Virtual cash balance: $%.2f\n", user->cash);
}

void deposit_cash(Investor *user) {
    double amount = read_double("Deposit amount:\n(0 = back) $");
    if (went_back()) return;
    if (amount <= 0 || amount > 1000000.0) {
        printf("Amount must be between $0.01 and $1,000,000.00.\n");
        return;
    }
    user->cash += amount;
    user->deposited += amount;
    save_all_data();
    printf("Deposit successful. New balance: $%.2f\n", user->cash);
}

/* Sets a new password for target (asks for it, confirms it, new salt). */
void set_new_password(Investor *target) {
    char password[PASSWORD_LEN];
    if (!read_new_password(password, sizeof(password), 1)) { went_back(); return; }
    generate_salt(target->salt);
    hash_password(password, target->salt, target->hash);
    memset(password, 0, sizeof(password));
    save_all_data();
    printf("Password updated for %s.\n", target->name);
}

void change_own_password(Investor *user) {
    char old_pw[PASSWORD_LEN], hash[HASH_HEX_LEN + 1];
    read_password("Current password[0 = Back]: ", old_pw, sizeof(old_pw));
    if (went_back()) return;
    hash_password(old_pw, user->salt, hash);
    memset(old_pw, 0, sizeof(old_pw));
    if (!hashes_equal(hash, user->hash)) {
        printf("Current password is incorrect.\n");
        return;
    }
    set_new_password(user);
}

/* ================= text file: data/investors.txt ================= */

void load_investors(void) {
    FILE *fp = fopen(INVESTOR_FILE, "r");
    char line[LINE_LEN], *f[8];
    int lineno = 0;
    if (!fp) return;

    while (read_data_line(fp, line, sizeof(line), &lineno)) {
        int id;
        double cash, deposited;
        Role role;
        Investor *n;

        if (split_fields(line, f, 8) != 8 || !parse_int(f[0], &id) || id <= 0) goto bad;
        if (strcmp(f[1], "admin") == 0) role = ROLE_ADMIN;
        else if (strcmp(f[1], "investor") == 0) role = ROLE_INVESTOR;
        else goto bad;
        if (!f[2][0] || strlen(f[2]) >= NAME_LEN) goto bad;
        if (!f[3][0] || strlen(f[3]) >= EMAIL_LEN) goto bad;
        if (strlen(f[4]) != SALT_HEX_LEN || strlen(f[5]) != HASH_HEX_LEN) goto bad;
        if (!parse_double(f[6], &cash) || !parse_double(f[7], &deposited)) goto bad;

        n = (Investor *)malloc(sizeof(Investor));
        if (!n) break;
        memset(n, 0, sizeof(*n));
        n->id = id; n->role = role; n->cash = cash; n->deposited = deposited;
        copy_str(n->name, sizeof(n->name), f[2]);
        copy_str(n->email, sizeof(n->email), f[3]);
        copy_str(n->salt, sizeof(n->salt), f[4]);
        copy_str(n->hash, sizeof(n->hash), f[5]);
        append_investor(n);
        continue;
    bad:
        warn_bad_line(INVESTOR_FILE, lineno);
    }
    fclose(fp);
}

void save_investors(void) {
    char tmp[64];
    FILE *fp = open_for_save(INVESTOR_FILE, tmp, sizeof(tmp));
    Investor *p;
    if (!fp) { printf("Warning: could not save investors.\n"); return; }
    fprintf(fp, "# id|role|name|email|salt|password_hash|cash|total_deposited\n");
    for (p = investors; p; p = p->next)
        fprintf(fp, "%d|%s|%s|%s|%s|%s|%.2f|%.2f\n", p->id, role_name(p->role),
                p->name, p->email, p->salt, p->hash, p->cash, p->deposited);
    if (!commit_save(fp, INVESTOR_FILE, tmp)) printf("Warning: could not save investors.\n");
}
