import csv
with open("docs/sm83.csv", newline="") as f:
    rows = list(csv.DictReader(f))
assert len(rows)==512
assert {(r["page"],r["opcode"]) for r in rows} == {(p,f"{i:02X}") for p in ("BASE","CB") for i in range(256)}
for r in rows:
    for suffix in ("_taken","_not_taken"):
        seq = r["sequence" if suffix == "_taken" else "sequence_not_taken"]
        assert len(seq.split()) == int(r["M"+suffix] or 0), r
print("512 opcode entries OK")
