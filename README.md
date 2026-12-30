# Online subset sum with a three-way XOR merge

[Reference C++17](simple.cpp) · [Optimized C++17](hybrid.cpp) · [Interactive example](index.html) · [Tests](test.py) · [Build and run](#running-the-example)

To step through the merge, download [index.html](index.html) and open it locally. Try changing the old step while keeping the new weight fixed. The merge visits different positions but produces the same new sums. The demo runs offline.

Can a three-way merge use its own output as the third input? For online subset sum, it can. Each time the merge emits a sum $x$, it schedules one more candidate $x+p$ for later. The only data structure it needs for this is the output vector itself.

In [Um_nik's tutorial](https://codeforces.com/blog/entry/160077), the key to linear time is to spend $O(1+d_{i-1}+d_i)$ on item $i$, where $d_i$ is the number of sums that become reachable at this step. Here is another way to get that bound. It uses the fact that two XOR differences commute, and it works even if the initial set of reachable sums has no reflection symmetry.

We receive positive integers $a_1,\ldots,a_n$ one at a time. After each insertion, we want to report **all newly reachable subset sums** before reading the next item. Let $S=\sum_i a_i$. The total time is $O(S)$ with $O(S)$ space. We keep all subset sums, including those above any particular query target. Each item may be used at most once.

## Two numbers for a long progression

Suppose we have seen $m$ copies of $2$. The reachable sums are $F=\{0,2,4,\ldots,2m\}$. Write $F+t=\{x+t:x\in F\}$ and use $\oplus$ for symmetric difference. Then

$$
F\oplus(F+2)=\{0,2m+2\}.
$$

If the next item is another $2$, there is only one new sum, $2m+2$. The interesting case is when the next item is a $3$. Can we still use these two endpoints?

Define $\Delta_t F=F\oplus(F+t)$. We will keep the reachable set $F$ for membership queries and a sorted list $E=\Delta_p F$ for some positive step $p$. Initially $F=\{0\}$, $p=1$ and $E=\{0,1\}$.

## Why compute twice as many sums?

At step $i$, write $a=a_i$ and let $D=D_i$ denote the new sums, so $d_i=|D_i|$. Our actual update is $F'=F\cup(F+a)$. Write

$$
H=\Delta_a F,\qquad D=(F+a)\setminus F,\qquad L=F\setminus(F+a).
$$

We want $D$, but we will compute $H$ first. The sets $F$ and $F+a$ have equal size. Remove their intersection from both and we get $|L|=|D|$. Thus $H$ is the disjoint union of $L$ and $D$, and **$|H|=2d_i$**. A membership test in $F$ tells us which half a position belongs to.

Computing the extra half buys us a useful identity. Expanding either $\Delta_p\Delta_a F$ or $\Delta_a\Delta_p F$ gives the XOR of the same four sets,

$$
F,\quad F+p,\quad F+a,\quad F+p+a.
$$

Hence $\Delta_p H=\Delta_a E$. Moving one term to the other side gives

$$
\boxed{H=E\oplus(E+a)\oplus(H+p)}.
$$

## A merge that reads its own output

For a set $A$, let $A[x]$ be its indicator, with negative indices set to zero. The equation above says

$$
H[x]=E[x]\oplus E[x-a]\oplus H[x-p].
$$

Since $p>0$, the last bit is already known when we reach $x$. Instead of scanning every coordinate, merge three increasing streams.

1. Read $E$ from left to right.
2. Read the same list again, adding $a$ to each entry.
3. Read the part of $H$ we have already written, adding $p$ to each entry.

Take the smallest available head $v$ and advance **every** stream whose head equals $v$. Append $v$ to $H$ if it occurs once or three times. Each append puts a new candidate $v+p$ at the end of the third stream. In this C++17 snippet, `INT_MAX` larger than any candidate in the example problem.

```cpp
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
```

**Why can we skip gaps?** Suppose $y$ is the first missed output before the next head. Neither of the first two streams contributes at $y$, so $H[y-p]=1$. Since $y-p<y$, we have already emitted $y-p$. That would put $y$ in the third stream, a contradiction.

**Why does the third stream stop?** The bit recurrence determines a unique solution from left to right. The finite set $F\oplus(F+a)$ satisfies it. Therefore the merge can emit only finitely many values. After the last output, only finitely many unconsumed heads remain. Each iteration consumes at least one entry, even when two heads cancel. We consume exactly $2|E|+|H|$ entries in total.

Back to the copies of $2$. With $a=3$, the first two streams are $\{0,2m+2\}$ and $\{3,2m+5\}$. Emitting $0$ starts an even progression in the third stream. Emitting $3$ starts an odd one. The two progressions stop by cancellation at $2m+2$ and $2m+5$, respectively. Removing the old sums leaves $3,5,\ldots,2m+3$.

For a three-way tie, try $F=\{0,1\}$, $p=1$, $a=2$. The first two streams both contain $2$, and emitting $1$ puts another $2$ in the third. We must keep it.

## Paying for the next merge

The last thing we need is a short input list for the next merge. Rebuilding it by scanning $F'$ would lose the time we just saved.

Set the next step to $a$. Since $D$ is disjoint from $F$, we have $F'=F\oplus D$. Therefore

$$
\begin{aligned}
E' &= \Delta_a F' \\
   &= H\oplus D\oplus(D+a) \\
   &= L\oplus(D+a).
\end{aligned}
$$

Both $L$ and $D$ are sorted subsequences of $H$. A two-way merge gives $E'$ and, crucially,

$$
|E'|\le |L|+|D|=2d_i.
$$

Today's difference $H$ has size $2d_i$ and tomorrow's input $E'$ has size at most $2d_i$. Taking $d_0=1$, the merge and update cost $O(1+d_{i-1}+d_i)$ per item. Every positive sum is new at most once. If $R$ distinct positive sums are ever reached, the online work is $O(n+R)$ with constant-time membership and insertion. Since $n\le S$ and $R\le S$, even including initialization of a direct-address table we get $O(S)$ total time.

Two details about the bound are worth keeping in mind.

- It is linear in the **sum of the weights**. A single insertion can still produce millions of new sums.
- For an arbitrary sorted finite seed set $F_0$ of nonnegative integers, we can build $E_0=F_0\oplus(F_0+1)$ in one merge. With the same membership assumption, the work excluding table initialization is $O(n+|F_0|+\sum_i d_i)$. For example, $F_0=\{0,1,4\}$ works as is. Modulo $m$, however, $x-p$ can wrap around. The left-to-right argument then breaks.

## When the answer determines the next item

[Luogu U769483](https://www.luogu.com.cn/problem/U769483) adds a score to this problem. A playlist for a new sum $x$ must contain today's song of length $a$. Remove it and let $j$ be the latest day used among the remaining songs, or zero for the empty playlist. We want the maximum of $i-j$ for each new $x$.

Let $\operatorname{born}[y]$ be the first day on which $y$ was reachable, with $\operatorname{born}[0]=0$. The earliest possible $j$ is exactly $\operatorname{born}[x-a]$, so

$$
r_i=\sum_{x\in D_i}\bigl(i-\operatorname{born}[x-a_i]\bigr).
$$

Starting with $r_0=0$, the judge supplies encoded values $b_i$. We decode each one with `a[i] = b[i] ^ r[i-1]`, so the items must be processed in order.

For the decoded sequence $2,2,4,1$, just before day four we have $F=\{0,2,4,6,8\}$ and $p=4$. With $a=1$ the merge starts from $E=\{0,2,10,12\}$ and $E+1=\{1,3,11,13\}$.

- The first four outputs $0,1,2,3$ feed $4,5,6,7$ into the third stream.
- It keeps going through $8,9$. At $10$, the candidate from $6+4$ meets the $10$ in $E$. They cancel, so no $14$ is produced. The same happens at $11,12,13$.
- We get $H=\{0,\ldots,9\}$ and $D=\{1,3,5,7,9\}$. The five scores are $4,3,2,1,1$, for a total of $11$. The next difference is just $\{0,10\}$.

## How the accepted implementation fits in memory

For $n\le 10^6$ and $S\le 5\cdot10^7$, dense arrays of positions can be expensive. [The accepted submission](https://www.luogu.com.cn/record/317743186) packs coordinate $x$ into bit `x & 63` of word `x >> 6`. It stores the full membership bitmap and only the nonzero words of each difference, in increasing order of word index. The scalar algorithm above is already linear. Packing reduces memory use and lets one merge operation handle many adjacent bits.

### Shifts within a word

For a shift $64q+r$, a source word at index $w$ contributes to words $w+q$ and, if $r>0$, $w+q+1$. We can combine contributions to the second word in a single carry. The code checks for zero offsets to avoid shifting a 64-bit integer by 64.

If $p\ge64$, the third stream reads only earlier words. When $0<p<64$, the third stream also reads part of the **current** word. Let $v$ collect the other contributions, including the incoming carry. Write $T$ for a left shift by $p$ within a 64-bit word. The unknown word satisfies $h=v\oplus Th$.

Substitution gives $h=v\oplus Tv\oplus T^2h$. The next substitution leaves $T^4h$, and so on. Doubling the shift produces the truncated XOR sum in at most six iterations.

```cpp
for (int s = p; s < 64; s *= 2) v ^= v << s;
```

For $p=3$ the first two iterations combine the original word shifted by $0,3,6,9$ bits. After all iterations, `v` is the solved word. Its high bits supply the carry for the next word.

In `update`, one stream reads $L$ and the other writes the new bits while forming $D+a$. A shifted word never lands before its source. Reading the first stream first on a tie preserves the old membership bits.

### Two small shifts

When $a,p<64$, `small` computes each needed word of $H$ directly from two adjacent words of the membership bitmap. It can skip to the next nonzero word of $E$ if there are no pending contributions from $E+a$, $H+p$ or $D+a$. In a skipped word the only possible recurrence is $h=Th$, whose unique solution is zero.

The previous bitmap word may already contain today's new bits. The line `src ^= carry` removes their contribution so that today's item cannot be used twice. The same carry is needed in the expression for $E'$. Every extra word visited because of a spill can be charged to its source word, and $D$ is a subset of $H$. The bound is still $O(1+|E|+|H|)$.

### Repeated weights

Suppose today's weight $a$ last appeared on day $j$. If $\operatorname{born}[y]<j$, the copy from day $j$ already made $y+a$ reachable. It suffices to try predecessors from $D_j,\ldots,D_{i-1}$. Including $D_j$ is essential. For input weights $2,2$, day two needs the $2$ discovered on day one to produce $4$.

The optimized solver uses this shortcut only when $i-j\le3$. Each sum can then be scanned on at most three subsequent days. The arrays `born` and `order` and the day's score are updated immediately. The bitmap and $E$ can wait.

Let $U$ be the set of pending additions and $p$ the last step used by a regular merge. Just before the next such merge, `refresh` inserts $U$ into the bitmap and updates the difference by

$$
E\gets E\oplus U\oplus(U+p).
$$

For $W$ bitmap words, if $|U|\ge\lfloor W/4\rfloor$, scanning the bitmap costs $O(1+|U|)$. Otherwise four levels of bit masks list the touched words in order. Four levels suffice because $2W<64^4$ at this limit. Each marked word can be charged to a write even if its bits end up cancelling.

Between successive regular days $j$ and $i$, the old list has at most $2d_j$ positions. The refreshed list has at most $2d_j+2|U|$. The refresh and next merge therefore cost $O(1+d_j+|U|+d_i)$. Each pending addition belongs to just one such interval. If the input ends with deferred updates, all answers have already been printed.

### Cost of the two programs

- `simple.cpp` grows its day array through the current prefix sum. This initializes $O(S)$ cells overall, even if $R$ is small. Its vectors store individual positions. Use it for studying the algorithm and checking small cases.
- `hybrid.cpp` reserves $O(M)$ space for the judge limit $M=50\,000\,000$. The online phase takes $O(n+R)$ time after setup, or $O(M+n+R)$ including full zero initialization. The two largest arrays, `born` and `order`, occupy about 191 MiB each. The temporary differences need room for positions up to $2M$, even though reachable sums never exceed $M$.

## Running the example

The first line is $n$. The second contains $n$ encoded integers $b_i$. Start with $r_0=0$ and recover $a_i$ as the bitwise XOR of $b_i$ and $r_{i-1}$. Print one score per line. Both solvers read the encoded values and accumulate scores in 64 bits.

```sh
g++ -std=c++17 -O2 simple.cpp -o simple
g++ -std=c++17 -O2 hybrid.cpp -o hybrid
printf '4\n2 3 5 2\n' | ./hybrid
python3 test.py ./simple ./hybrid
```

The example prints `1`, `1`, `3` and `11` on separate lines. The [test script](test.py) uses only the Python 3 standard library. It checks 48 cases per solver, including exhaustive subset enumeration on small inputs, descending 0/1 DP, shifts near multiples of 64, a dense refresh and a score above $2^{32}$.

## Related work

[Um_nik's post](https://codeforces.com/blog/entry/160077) finds starts of arithmetic progressions using complement symmetry. [Aurora5090's explanation in Chinese](https://www.cnblogs.com/aurora5090/p/24079971) views the same boundaries as runs of ones along residue classes.

The observation that half of a shift's symmetric difference consists of new sums already appears in [Axiotis, Backurs and Tzamos](https://arxiv.org/pdf/1807.04825#page=3) and [Fast and Simple Modular Subset Sum](https://arxiv.org/pdf/2008.10577#page=5). Section 2 of [Le and Le](https://arxiv.org/pdf/2609.30992v4#page=3) uses growth to pay for the next scan and changes directions by rebuilding runs on cycles. The trick here is that on the ordinary integer line, $x-p<x$ lets us change direction by merging in increasing order.

**AI disclosure.** ChatGPT helped derive and check the recurrence, write the implementations and tests, and draft the original Chinese article and this English adaptation.
