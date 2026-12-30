// U769483 - Old Tunes and New Songs | C++17 | n <= 10^6, sum(a) <= 5 * 10^7
// F is the reachable bitmap. Store E = F xor (F << p) as sparse 64-bit words.
// H = F xor (F << a) contains every new sum in D, and |H| = 2|D|.
// Online work takes O(n + sum |D|). Arrays use the problem's maximum sum.
// If a occurred in the last three days, scan only sums first reached on or after
// its last occurrence. Defer bitmap updates but compute each answer online.
#include <bits/stdc++.h>
using namespace std;
using i64 = long long;
using u64 = unsigned long long;

constexpr int M = 50'000'000;
constexpr int W = M / 64 + 2;
constexpr int INF = 1 << 28;

struct Block {
    u64 bits;
    int id;
};

int born[M + 1];
u64 reach[W];
Block pool[2][W * 2];
Block *E = pool[0], *H = pool[1];
int ne, nh, p;

// Group sums by their first day of reachability. Day zero contributes only 0.
int order[M + 1], tail;

// Compute H = E xor (E << a) xor (H << p).
// E and H list nonzero words by index. Any carry goes to the very next word.
void build(int a) {
    const int q = a >> 6, d = a & 63, t = p >> 6, r = p & 63;
    nh = 0;
    int i = 0, j = 0, k = 0, w = -1;
    u64 carry = 0;
    for (;;) {
        int x = i < ne ? E[i].id : INF;
        int y = j < ne ? E[j].id + q : INF;
        int z = t && k < nh ? H[k].id + t : INF;
        w = carry ? w + 1 : min(x, min(y, z));
        if (w == INF) break;
        u64 v = exchange(carry, 0ULL);
        if (w == x) v ^= E[i++].bits;
        if (w == y) {
            u64 b = E[j++].bits;
            v ^= b << d;
            if (d) carry ^= b >> (64 - d);
        }
        if (t) {
            if (w == z) {
                u64 b = H[k++].bits;
                v ^= b << r;
                if (r) carry ^= b >> (64 - r);
            }
        } else if (v) {
            // For p < 64, solve h = v xor (h << p) within the current word.
            for (int s = p; s < 64; s *= 2) v ^= v << s;
            carry ^= v >> (64 - p);
        }
        if (v) H[nh++] = {v, w};
    }
}

// D = H & ~F. The next E equals (H & F) xor (D << a).
// The first stream must read a word before the second stream updates it.
i64 update(int day, int a) {
    int q = a >> 6, d = a & 63;
    int i = 0, j = 0, w = -1;
    u64 carry = 0;
    i64 ans = 0;
    ne = 0;
    while (i < nh || j < nh || carry) {
        int x = i < nh ? H[i].id : INF;
        int y = j < nh ? H[j].id + q : INF;
        w = carry ? w + 1 : min(x, y);
        u64 v = exchange(carry, 0ULL);
        if (w == x) v ^= H[i++].bits & reach[x];
        if (w == y) {
            int id = H[j].id;
            u64 add = H[j++].bits & ~reach[id];
            v ^= add << d;
            if (d) carry ^= add >> (64 - d);
            reach[id] |= add;
            while (add) {
                int b = id * 64 + __builtin_ctzll(add);
                add &= add - 1;
                ans += day - born[b - a];
                born[b] = day;
                order[tail++] = b;
            }
        }
        if (v) E[ne++] = {v, w};
    }
    return ans;
}

// If both shifts are below 64, reconstruct H directly from the reachable bitmap
// to skip a second merge. The carry holds new bits from the previous word.
i64 small(int day, int a) {
    i64 ans = 0;
    int i = 0, w = -1, m = 0;
    u64 carry = 0;
    bool more = false;
    while (i < ne || more) {
        w = more ? w + 1 : E[i].id;
        u64 e = (i < ne && E[i].id == w) ? E[i++].bits : 0;
        u64 old = reach[w];
        u64 src = old << a;
        if (w) src |= reach[w - 1] >> (64 - a);
        src ^= carry; // Remove today's bits shifted in from the previous word.
        u64 h = old ^ src;
        u64 add = src & ~old;
        u64 next = (old & h) ^ (add << a) ^ carry;
        carry = add >> (64 - a);
        more = ((e >> (64 - a)) | (h >> (64 - p)) | carry) != 0;
        if (next) H[m++] = {next, w};
        if (add) {
            reach[w] = old | add;
            while (add) {
                int x = w * 64 + __builtin_ctzll(add);
                add &= add - 1;
                ans += day - born[x - a];
                born[x] = day;
                order[tail++] = x;
            }
        }
    }
    swap(E, H);
    ne = m;
    return ans;
}

// Rebuild E once after a batch of deferred updates.
// Four levels of flags mark possibly nonempty words in tmp, since 2W < 64^4.
constexpr int U = 2 * W;
u64 tmp[U], lev1[(U + 63) / 64], lev2[(U + 4095) / 4096], lev3[64], top;

inline void toggle(int w, u64 mask) {
    if (tmp[w] == 0) {
        int a = w >> 6, b = a >> 6, c = b >> 6;
        lev1[a] |= 1ULL << (w & 63);
        lev2[b] |= 1ULL << (a & 63);
        lev3[c] |= 1ULL << (b & 63);
        top |= 1ULL << c;
    }
    tmp[w] ^= mask;
}

inline int popbit(u64 &x) {
    int b = __builtin_ctzll(x);
    x &= x - 1;
    return b;
}

void refresh(int start) {
    // With enough pending sums, scanning all words costs O(tail - start).
    if (tail - start >= W / 4) {
        for (int j = start; j < tail; ++j) {
            int x = order[j];
            reach[x >> 6] |= 1ULL << (x & 63);
        }
        ne = 0;
        int q = p >> 6, d = p & 63;
        for (int w = 0; w <= (M + p) / 64; ++w) {
            u64 b = w < W ? reach[w] : 0;
            if (w >= q) b ^= reach[w - q] << d;
            if (d && w > q) b ^= reach[w - q - 1] >> (64 - d);
            if (b) E[ne++] = {b, w};
        }
        return;
    }
    for (int i = 0; i < ne; ++i) toggle(E[i].id, E[i].bits);
    for (int j = start; j < tail; ++j) {
        int x = order[j];
        u64 v = 1ULL << (x & 63);
        reach[x >> 6] |= v;
        toggle(x >> 6, v);
        x += p;
        toggle(x >> 6, 1ULL << (x & 63));
    }
    ne = 0;
    while (top) {
        int c = popbit(top);
        while (lev3[c]) {
            int b = c * 64 + popbit(lev3[c]);
            while (lev2[b]) {
                int a = b * 64 + popbit(lev2[b]);
                while (lev1[a]) {
                    int w = a * 64 + popbit(lev1[a]);
                    u64 mask = exchange(tmp[w], 0ULL);
                    if (mask) E[ne++] = {mask, w};
                }
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n;
    if (!(cin >> n)) return 0;
    reach[0] = 1;
    p = 1;
    ne = 1;
    E[0] = {3, 0};
    tail = 1;
    order[0] = 0;
    int pending = 1;
    constexpr int K = 3;
    int last[K + 1] = {}, beginDay[K + 1] = {};
    i64 ans = 0;
    for (int day = 1; day <= n; ++day) {
        i64 b;
        cin >> b;
        int a = int(b ^ ans);
        int j = day - 1;
        while (j > 0 && day - j <= K && last[j % (K+1)] != a) --j;
        last[day % (K+1)] = a;
        beginDay[day % (K+1)] = tail;
        // If born[x] < j, then x + a was reachable when a arrived on day j.
        // Scan sums first reached on days in [j, day), excluding today's additions.
        if (j > 0 && day - j <= K) {
            ans = 0;
            for (int t = j; t < day; ++t) {
                int l = beginDay[t % (K+1)], r = beginDay[(t+1) % (K+1)];
                int old = tail;
                for (int i = l; i < r; ++i) {
                    if (i + 24 < r)
                        __builtin_prefetch(born + order[i + 24] + a, 1, 1);
                    int x = order[i] + a;
                    if (!born[x]) {
                        born[x] = day;
                        order[tail++] = x;
                    }
                }
                ans += (i64)(tail - old) * (day - t);
            }
        } else {
            // The deferred new sums U change E by precisely U xor (U << p).
            if (pending < tail) refresh(pending);
            if (a < 64 && p < 64) ans = small(day, a);
            else {
                if (a == p) {
                    nh = ne;
                    copy_n(E, ne, H);
                } else build(a);
                ans = update(day, a);
            }
            p = a;
            pending = tail;
        }
        cout << ans << '\n';
    }
    return 0;
}
