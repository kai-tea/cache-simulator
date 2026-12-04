"""Portfolio checks, added after coursework; one SystemC process per simulation."""
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def run(*args):
    return subprocess.run([str(ROOT / "project"), *args], cwd=ROOT,
                          capture_output=True, text=True, timeout=15)


checks = 0
for mapping, expected in [("0", (0, 4)), ("1", (1, 3))]:
    result = run("--num-cache-levels", "1", "--cacheline-size", "4",
                 "--num-lines-l1", "16", "--latency-cache-l1", "1",
                 "--mapping-strategy", mapping, "test/lru/lru_test.csv")
    assert result.returncode == 0, result.stderr
    counts = tuple(int(re.search(rf"{name}:\s+(\d+)", result.stdout)[1])
                   for name in ("Hits", "Misses"))
    assert counts == expected, (mapping, counts, expected)
    checks += 1

for path in sorted((ROOT / "test/csv").glob("*.csv")):
    result = run(str(path))
    valid = path.name in {"valid.csv", "hex_dec.csv"}
    assert (result.returncode == 0) == valid, (path.name, result.stderr)
    checks += 1

for option, value in [("--num-cache-levels", "0"), ("--num-cache-levels", "4"),
                      ("--cacheline-size", "3"), ("--mapping-strategy", "2"),
                      ("--cycles", "0")]:
    result = run(option, value, "test/csv/valid.csv")
    assert result.returncode != 0, (option, value)
    checks += 1

print(f"Passed {checks} portfolio smoke checks.")
