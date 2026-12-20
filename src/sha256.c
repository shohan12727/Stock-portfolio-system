#include <stdint.h>
#include "app.h"

/* Small, self-contained SHA-256 (FIPS 180-4). No external library needed. */

#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static void sha256_block(uint32_t st[8], const unsigned char blk[64]) {
    uint32_t w[64], a, b, c, d, e, f, g, h, t1, t2, s0, s1;
    int i;

    for (i = 0; i < 16; i++)
        w[i] = ((uint32_t)blk[i * 4] << 24) | ((uint32_t)blk[i * 4 + 1] << 16) |
               ((uint32_t)blk[i * 4 + 2] << 8) | (uint32_t)blk[i * 4 + 3];
    for (i = 16; i < 64; i++) {
        s0 = ROTR(w[i - 15], 7) ^ ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        s1 = ROTR(w[i - 2], 17) ^ ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    a = st[0]; b = st[1]; c = st[2]; d = st[3];
    e = st[4]; f = st[5]; g = st[6]; h = st[7];
    for (i = 0; i < 64; i++) {
        t1 = h + (ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
        t2 = (ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    st[0] += a; st[1] += b; st[2] += c; st[3] += d;
    st[4] += e; st[5] += f; st[6] += g; st[7] += h;
}

void sha256(const unsigned char *data, size_t len, unsigned char out[32]) {
    uint32_t st[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                      0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    unsigned char blk[128];
    size_t i, full = len / 64, rem = len % 64, total;
    uint64_t bits = (uint64_t)len * 8;

    for (i = 0; i < full; i++) sha256_block(st, data + i * 64);

    memset(blk, 0, sizeof(blk));
    if (rem) memcpy(blk, data + full * 64, rem);
    blk[rem] = 0x80;
    total = (rem < 56) ? 64 : 128;
    for (i = 0; i < 8; i++) blk[total - 1 - i] = (unsigned char)(bits >> (8 * i));
    sha256_block(st, blk);
    if (total == 128) sha256_block(st, blk + 64);

    for (i = 0; i < 8; i++) {
        out[i * 4]     = (unsigned char)(st[i] >> 24);
        out[i * 4 + 1] = (unsigned char)(st[i] >> 16);
        out[i * 4 + 2] = (unsigned char)(st[i] >> 8);
        out[i * 4 + 3] = (unsigned char)(st[i]);
    }
}

static void to_hex(const unsigned char *in, size_t n, char *out) {
    static const char digits[] = "0123456789abcdef";
    size_t i;
    for (i = 0; i < n; i++) {
        out[i * 2]     = digits[in[i] >> 4];
        out[i * 2 + 1] = digits[in[i] & 15];
    }
    out[n * 2] = '\0';
}

/* A salt only has to be unique per user (it is not secret). */
void generate_salt(char out_hex[SALT_HEX_LEN + 1]) {
    unsigned char raw[SALT_BYTES];
    int ok = 0;
#ifndef _WIN32
    FILE *fp = fopen("/dev/urandom", "rb");
    if (fp) {
        ok = (fread(raw, 1, sizeof(raw), fp) == sizeof(raw));
        fclose(fp);
    }
#endif
    if (!ok) {  /* fallback: mix time, clock and rand() through SHA-256 */
        static unsigned counter = 0;
        unsigned char mix[64], digest[32];
        unsigned long long t = (unsigned long long)time(NULL);
        unsigned long long c = (unsigned long long)clock();
        unsigned long long r = ((unsigned long long)rand() << 16) ^ (unsigned long long)rand();
        memset(mix, 0, sizeof(mix));
        memcpy(mix, &t, sizeof(t));
        memcpy(mix + 8, &c, sizeof(c));
        memcpy(mix + 16, &r, sizeof(r));
        counter++;
        memcpy(mix + 24, &counter, sizeof(counter));
        {   const void *where = out_hex;          /* stack address adds a little extra variety */
            memcpy(mix + 32, &where, sizeof(where)); }
        sha256(mix, sizeof(mix), digest);
        memcpy(raw, digest, sizeof(raw));
    }
    to_hex(raw, sizeof(raw), out_hex);
}

/* hash = SHA-256 repeated HASH_ROUNDS times over (previous hash + salt + password) */
void hash_password(const char *password, const char *salt_hex, char out_hex[HASH_HEX_LEN + 1]) {
    unsigned char buf[256], h[32];
    size_t pl = strlen(password), sl = strlen(salt_hex);
    int r;

    if (pl > PASSWORD_LEN - 1) pl = PASSWORD_LEN - 1;
    if (sl > SALT_HEX_LEN) sl = SALT_HEX_LEN;

    memcpy(buf, salt_hex, sl);
    memcpy(buf + sl, password, pl);
    sha256(buf, sl + pl, h);
    for (r = 0; r < HASH_ROUNDS; r++) {
        memcpy(buf, h, 32);
        memcpy(buf + 32, salt_hex, sl);
        memcpy(buf + 32 + sl, password, pl);
        sha256(buf, 32 + sl + pl, h);
    }
    memset(buf, 0, sizeof(buf));   /* do not leave the password in memory */
    to_hex(h, 32, out_hex);
}

/* Compares without stopping at the first difference. */
int hashes_equal(const char *a, const char *b) {
    unsigned char diff = 0;
    int i;
    for (i = 0; i < HASH_HEX_LEN; i++) diff |= (unsigned char)(a[i] ^ b[i]);
    return diff == 0;
}
