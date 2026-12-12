import csv

ops = "- F X D L H I RBC WBC RDE WDE RHL WHL Ra16 Wa16 Ra8 Wa8 RC WC Wlo Whi SH SL PL PH".split()
with open("docs/sm83.csv", newline="") as source:
    for row in csv.DictReader(source):
        if row["asm"] == "PREFIX":
            continue
        for f in [0, 0x10, 0x80, 0xf0]:
            cond = row["asm"].split()[-1].split(",")[0]
            taken = not row["M_not_taken"] or {
                "NZ": not f & 128, "Z": f & 128, "NC": not f & 16, "C": f & 16
            }[cond]
            path = row["sequence" if taken else "sequence_not_taken"].split()
            print(row["page"], int(row["opcode"], 16), f, int(bool(taken)), row["bytes"],
                  len(path), *(ops.index(op) for op in path), row["asm"])
