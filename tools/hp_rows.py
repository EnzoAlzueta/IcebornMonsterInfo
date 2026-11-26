"""Offline panel rows for recognized large monsters on profile 421810."""

import math
from pathlib import Path
import re


catalog = Path(__file__).resolve().parents[1] / "src/large_monsters.inc"
SPECIES = {int(key): name for key, name in
           re.findall(r'^MONSTER\((\d+), "([^"]+)"\)$', catalog.read_text(), re.MULTILINE)}


def panel_rows(profile, frame):
    quest = frame.get("quest")
    if profile != "421810" or not quest or len(quest) != 2:
        return []
    if quest[0] <= 0 or quest[1] != 2:
        return []
    rows = []
    for row in frame.get("monsters", []):
        name = SPECIES.get(row["monster_id"])
        hp, maximum = row.get("hp"), row.get("max_hp")
        if not name or not all(isinstance(v, (int, float)) and math.isfinite(v)
                               for v in (hp, maximum)):
            continue
        if 0 < hp <= maximum:
            rows.append((row["instance"], name, hp, maximum, 100 * hp / maximum))
    return sorted(rows)
