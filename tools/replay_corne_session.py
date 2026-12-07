"""Replay logged Corne source patches into temporary clones for recovery."""

import json
import re
import subprocess
import sys


session, start, cutoff = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
replayed = 0
failed = []
for index, line in enumerate(open(session)):
    if index >= cutoff:
        break
    if index < start:
        continue
    item = json.loads(line)
    payload = item.get("payload", {})
    if item.get("type") != "response_item" or payload.get("type") != "custom_tool_call":
        continue
    script = payload.get("input", "")
    if "tools.apply_patch" not in script:
        continue
    match = re.search(r"const patch\s*=\s*(\"(?:\\.|[^\"\\])*\")", script)
    if not match:
        match = re.search(r"tools\.apply_patch\((\"(?:\\.|[^\"\\])*\")\)", script)
    if not match:
        failed.append((index, "unrecognized patch syntax"))
        continue
    patch = json.loads(match.group(1))
    result = subprocess.run(["apply_patch"], input=patch, text=True, capture_output=True)
    if result.returncode:
        failed.append((index, result.stdout.strip() + result.stderr.strip()))
    else:
        replayed += 1
print(f"replayed={replayed} failed={len(failed)}")
for index, error in failed:
    print(index, error[:350])
