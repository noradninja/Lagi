"""Audit sampled native-effect forwarding across the renderer boundary.

The trace is transition-sampled; matched records do not prove displayed pixels,
effect duration, or game-state correctness. Empty capture is unobserved.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

MARKER = re.compile(r"\[NativeEffect(Submit|Append)\]")


def audit(lines):
    submitted, appended = Counter(), Counter()
    rejected = 0
    malformed = 0
    for line in lines:
        marker = MARKER.search(line)
        if not marker:
            continue
        entry = dict(re.findall(r"(\w+)=(\S+)", line[marker.end():]))
        try:
            key = tuple(int(entry[name],0) for name in
                        ("id","model","generation","polygons","mesh"))
            if min(key) < 0 or key[4] > key[3]:
                raise ValueError("invalid count")
            if marker[1] == "Submit":
                accepted = int(entry["accepted"])
                if accepted not in (0,1):
                    raise ValueError("invalid acceptance flag")
                if accepted == 0:
                    rejected += 1
                    continue
                submitted[key] += 1
            else:
                appended[key] += 1
        except (ValueError, KeyError):
            malformed += 1
    summary = {}
    for name, predicate in (("all",lambda k: True),
                            ("mesh",lambda k: k[4]>0)):
        a = Counter({k:v for k,v in submitted.items() if predicate(k)})
        b = Counter({k:v for k,v in appended.items() if predicate(k)})
        missing = a-b
        extra = b-a
        summary[name] = {
            "submit":sum(a.values()), "append":sum(b.values()),
            "matched":sum((a & b).values()),
            "unmatched_submissions":sum(missing.values()),
            "unmatched_appends":sum(extra.values()),
            "status":("mismatch" if missing or extra else
                      "matched" if a else "not observed"),
        }
    summary["rejected_submissions"] = rejected
    summary["malformed_rows"] = malformed
    summary["qualification"] = "Sampled forwarding only; not pixel visibility or effect lifetime."
    return summary


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("log",type=Path)
    args=p.parse_args()
    with args.log.open(encoding="utf-8",errors="replace") as f:
        result=audit(f)
    print(json.dumps(result,indent=2))
    if result["all"]["status"]=="mismatch" or result["malformed_rows"]:
        return 1
    return 0


if __name__=="__main__":
    raise SystemExit(main())
