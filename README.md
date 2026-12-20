# Stock Portfolio Management System

A terminal-based stock trading simulator written in standard C99. It keeps linked lists in memory and saves everything to **readable .txt files**.

## Features
- Investor registration and login (passwords are hashed, never stored)
- **Admin role**: list accounts, change stock prices, add stocks, view any investor, make reports, reset passwords
- Virtual cash, buy / sell, portfolio, transaction history
- Exact realized P/L (saved at sell time), unrealized P/L, net P/L and return %
- Text daily report (`data/report_<id>_<date>_<time>.txt`)

## Build (from the project folder)
    gcc -std=c99 -Wall -Wextra -Iinclude main.c src/*.c -o stock_manager

(VS Code: the "Build with GCC" task already lists every file.)

## Going back
Type `0` at a prompt marked `(0 = back)` to go back one step (name, email, password) or cancel the option and return to the menu. Nothing is changed when you go back.

## First run
No admin exists yet, so the program asks you to create one. There is no default password in the code.

## Data files (`data/`, plain text, `|` separated, lines starting with `#` are comments)
| File | Columns |
|------|---------|
| investors.txt | id\|role\|name\|email\|salt\|password_hash\|cash\|total_deposited |
| holdings.txt | investor_id\|symbol\|quantity\|average_price |
| transactions.txt | id\|investor_id\|type\|symbol\|quantity\|price\|total\|realized_pl\|timestamp |
| stocks.txt | symbol\|company\|price |

Files are written to `name.txt.tmp` first and then renamed, so a crash cannot leave a half-written file. Bad lines are skipped with a warning.

## Password storage
Each user gets a random 16-byte salt. The stored value is SHA-256 repeated 10,000 times over (previous hash + salt + password). The file shows only the salt and the hash. Forgotten passwords cannot be recovered; an admin can set a new one.

## Notes
- Educational simulator; it does not connect to a real exchange.
- New investors start with $10,000.00 virtual cash.
- Money is stored as `double` for simplicity. Production systems use integer cents or a decimal type.
- Stocks cannot be deleted (holdings and history refer to them); change the price instead.
