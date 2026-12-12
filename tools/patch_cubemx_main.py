#!/usr/bin/env python3
"""Idempotently integrate APP_Init / APP_RunOnce into CubeMX Core/Src/main.c.
Run AFTER CubeMX generated main.c. Makes a .bak backup when changes occur.
Does not remove or overwrite user changes.
"""
import argparse
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("main", nargs="?", default="cube/Core/Src/main.c")
args = parser.parse_args()
main = Path(args.main)
if not main.is_file():
    parser.error(f"not found: {main}")
s = main.read_text(encoding="utf-8")
required = ["/* USER CODE BEGIN Includes */", "/* USER CODE BEGIN 2 */", "/* USER CODE BEGIN 3 */"]
if not all(token in s for token in required):
    parser.error("CubeMX USER CODE markers missing; edit main.c manually")
repls = [
    ("/* USER CODE BEGIN Includes */", '#include "app.h"'),
    ("/* USER CODE BEGIN 2 */", "APP_Init();"),
    ("/* USER CODE BEGIN 3 */", "APP_RunOnce();"),
]
modified = s
for marker, line in repls:
    begin = modified.index(marker) + len(marker)
    end_marker = "/* USER CODE END " + marker.split("BEGIN ")[-1]
    end = modified.find(end_marker, begin)
    if end < 0:
        parser.error(f"closing marker missing for {marker}")
    if line not in modified[begin:end]:
        modified = modified[:begin] + "\n  " + line + modified[begin:]
if modified != s:
    main.with_suffix(".c.bak").write_text(s, encoding="utf-8")
    main.write_text(modified, encoding="utf-8")
    print(f"Patched {main}; backup: {main}.bak")
else:
    print("Already patched; no changes")
