"""Run with python3 test.py ./hybrid [./simple ...]. Standard library only."""

import random
import subprocess
import sys


def brute(a):
    # Enumerate all playlists, including different subsets with the same sum.
    choices = [(0, 0)]  # (sum, latest day)
    for day, w in enumerate(a, 1):
        old = {s for s, _ in choices}
        best = {}
        for s, last in choices:
            if s + w not in old:
                best[s + w] = max(best.get(s + w, 0), day - last)
        yield sum(best.values())
        choices += [(s + w, day) for s, _ in choices]


def dp(a):
    born = [0] + [-1] * sum(a)
    total = 0
    for day, w in enumerate(a, 1):
        score = 0
        for s in range(total, -1, -1):
            if born[s] >= 0 and born[s + w] < 0:
                born[s + w] = day
                score += day - born[s]
        total += w
        yield score


def dense(a):
    # Reachable sums stay contiguous. Only the last w old sums lead to new ones.
    born = [0]
    for day, w in enumerate(a, 1):
        assert 1 <= w <= len(born)
        yield day * w - sum(born[-w:])
        born.extend([day] * w)


def cases():
    yield [3, 5, 2, 7], [1, 3, 5, 7]
    yield [2, 2, 4, 1], [1, 1, 3, 11]
    yield [50_000_000], [1]
    rng = random.Random(769483)
    for _ in range(24):
        a = [rng.randint(1, 12) for _ in range(rng.randint(1, 11))]
        yield a, list(brute(a))
    edges = [1, 2, 3, 62, 63, 64, 65, 127, 128, 129, 511, 512, 513]
    for a in ([1, 2], [63] * 80, [64, 65, 1] * 15 + [127], edges * 2):
        yield a, list(dp(a))
    for _ in range(16):
        a = [rng.choice(edges + [rng.randint(1, 256)]) for _ in range(45)]
        yield a, list(dp(a))

    # The repeated 2^18 defers enough sums to force a dense refresh on day 21.
    a = [1 << i for i in range(19)] + [1 << 18] + [1] * 6000
    a += [sum(a) + 1, 1]
    answers = list(dense(a))
    assert answers[-2] > 2**32  # The final encoded input needs 64 bits too.
    yield a, answers


def main(solvers):
    if not solvers:
        sys.exit(__doc__)
    for case, (a, expected) in enumerate(cases(), 1):
        encoded = [w ^ r for w, r in zip(a, [0] + expected)]
        data = str(len(a)) + "\n" + " ".join(map(str, encoded)) + "\n"
        for solver in solvers:
            run = subprocess.run([solver], input=data, text=True, stdout=subprocess.PIPE,
                                 check=True, timeout=15)
            got = list(map(int, run.stdout.split()))
            if len(got) != len(expected):
                sys.exit(f"{solver}, case {case}: expected {len(a)} answers, got {len(got)}")
            for day, (x, y) in enumerate(zip(got, expected), 1):
                if x != y:
                    sys.exit(f"{solver}, case {case}, day {day}: expected {y}, got {x}")
    print(f"Passed {case} cases for each of {len(solvers)} solver(s).")


if __name__ == "__main__":
    main(sys.argv[1:])
