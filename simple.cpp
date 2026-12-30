// Reference implementation for Luogu U769483. Use hybrid.cpp at the full limit.
#include <bits/stdc++.h>
using namespace std;
using i64 = long long;

// E = F xor (F + p). Return H = F xor (F + a) in increasing order.
// Both shifts are positive. All candidate sums fit in int for this problem.
vector<int> change_step(const vector<int>& E, int p, int a) {
    vector<int> H;
    size_t i = 0, j = 0, k = 0;
    while (true) {
        int x = i < E.size() ? E[i]     : INT_MAX;
        int y = j < E.size() ? E[j] + a : INT_MAX;
        int z = k < H.size() ? H[k] + p : INT_MAX;
        int v = min({x, y, z});
        if (v == INT_MAX) break;

        bool u = (x == v), b = (y == v), c = (z == v);
        i += u;
        j += b;
        k += c;
        if (u ^ b ^ c) H.push_back(v);
    }
    return H;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    vector<int> born{0}; // -1 means unreachable
    vector<int> E{0, 1};
    int p = 1;
    i64 ans = 0;

    for (int day = 1; day <= n; ++day) {
        i64 b;
        cin >> b;
        int a = int(b ^ ans);
        born.resize(born.size() + a, -1);
        vector<int> H = change_step(E, p, a);

        vector<int> L, shifted;
        ans = 0;
        for (int x : H) {
            if (born[x] != -1) {
                L.push_back(x);
            } else {
                // x - a was reachable before today, even if we write born now.
                ans += day - born[x - a];
                born[x] = day;
                shifted.push_back(x + a);
            }
        }

        // E' = L xor (D + a). Both input arrays are already sorted.
        E.clear();
        set_symmetric_difference(L.begin(), L.end(), shifted.begin(), shifted.end(),
                                 back_inserter(E));
        p = a;
        cout << ans << '\n';
    }
}
