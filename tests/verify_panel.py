"""Compare native panel snapshots against the original offline model."""

import json
import math
import shlex
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from hp_rows import panel_rows


def verify(cases):
    lines = []
    expected = []
    for profile, frame, wanted in cases:
        monsters = frame["monsters"]
        quest, state = frame["quest"]
        lines.append(f"{profile} {quest} {state} {len(monsters)}")
        for m in monsters:
            lines.append(f"{int(m['instance'], 16)} {m['monster_id']} {m['hp']} {m['max_hp']}")
        expected.append(wanted)
    result = subprocess.run([ROOT / "build/replay_host.exe"], text=True, check=True,
                            input="\n".join(lines), capture_output=True)
    for index, (line, wanted) in enumerate(zip(result.stdout.splitlines(), expected, strict=True)):
        tokens = shlex.split(line)
        assert len(tokens) == 5 * len(wanted), index
        for i, (instance, name, current, maximum, percent) in enumerate(wanted):
            address, label, hp, cap, pct = tokens[i * 5:i * 5 + 5]
            assert (int(address), label) == (int(instance, 16), name), index
            assert all(math.isclose(float(a), b, rel_tol=1e-10)
                       for a, b in zip((hp, cap, pct), (current, maximum, percent))), index
    return len(expected)


def recorded(path):
    with path.open(encoding="utf-8") as stream:
        profile = json.loads(next(stream))["profile"]
        for line in stream:
            frame = json.loads(line)
            if "monsters" in frame:
                wanted = sorted(panel_rows(profile, frame), key=lambda r: int(r[0], 16))
                yield profile, frame, wanted


def fixtures():
    row = dict(instance="0x10", monster_id=27, hp=50, max_hp=100)
    other = dict(row, instance="0x20")
    examples = [
        ("421810", [1, 2], [other, row], 2),
        ("421810", [1, 2], [dict(row, max_hp=200)], 1),
        ("421810", [1, 2], [], 0),
        ("421810", [2, 2], [dict(row, hp=0), dict(other, hp=101)], 0),
        ("421810", [2, 2], [dict(row, max_hp=0)], 0),
        ("421810", [2, 1], [row], 0),
        ("421810", [0, 2], [row], 0),
        ("0", [2, 2], [row], 0),
        ("421810", [2, 2], [row] * 129, 0),
    ]
    for profile, quest, monsters, count in examples:
        frame = dict(quest=quest, monsters=monsters)
        wanted = panel_rows(profile, frame) if count else []
        assert len(wanted) == count
        yield profile, frame, wanted


if __name__ == "__main__":
    paths = sorted((ROOT / "captures").glob("*/survey.jsonl"))
    frames = sum(verify(recorded(path)) for path in paths)
    print(f"Verified {frames} native snapshots from {len(paths)} recordings and {verify(fixtures())} fixtures.")
