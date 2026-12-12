"""Compare decoded control signals with the assembly and paths in sm83.csv."""
import csv
import subprocess
import sys

INSN = "LOCK PREFIX NOP STOP HALT DI EI LD LDH ALU INC DEC ADD JR JP CALL RET RETI RST PUSH POP".split()
OPERANDS = ("B C D E H L [HL] A BC DE HL SP AF [BC] [DE] [HL+] [HL-] "
            "n8 n16 e8 a16 [a16] [a8] [C] SP+e8 -").split()
ALU = "ADD ADC SUB SBC AND XOR OR CP INC DEC CPL SCF CCF DAA RLCA RRCA RLA RRA CB".split()
SHIFT = "RLC RRC RL RR SLA SRA SWAP SRL".split()
COND = ["NZ", "Z", "NC", "C", "-"]
MICRO = ("- F X D L H I RBC WBC RDE WDE RHL WHL Ra16 Wa16 Ra8 Wa8 RC WC "
         "Wlo Whi SH SL PL PH").split()


def expected(row, f):
    """Use mnemonic and operand text, independent of opcode bit patterns."""
    mnemonic, _, args = row["asm"].partition(" ")
    operands = args.split(",") if args else []
    cond = "-"
    if mnemonic in ("JR", "JP", "CALL", "RET") and operands and operands[0] in COND:
        cond = operands.pop(0)
    z, c = bool(f & 8), bool(f & 1)
    taken = {"NZ": not z, "Z": z, "NC": not c, "C": c, "-": True}[cond]
    count = int(row["M_taken" if taken else "M_not_taken"])
    steps = row["sequence" if taken else "sequence_not_taken"].split()
    fields = dict(condition=COND.index(cond), taken=int(taken), cycles=count,
                  length=int(row["bytes"]), flags=int(row["ZNHC"] != "----"),
                  sequence=sum(MICRO.index(step) << (5*i) for i, step in enumerate(steps)))
    if row["page"] == "CB":
        if mnemonic in SHIFT:
            control = SHIFT.index(mnemonic)
        else:
            control = 8 * ("BIT RES SET".split().index(mnemonic) + 1) + int(operands.pop(0))
        fields.update(alu=ALU.index("CB"), cb=control)
        mnemonic = "ALU"
    elif mnemonic.startswith("ILLEGAL_"):
        mnemonic = "LOCK"
    elif mnemonic == "STOP":
        operands = []
    elif mnemonic == "RST":
        fields["vector"] = int(operands.pop()[1:], 16)
    elif mnemonic in ALU and (not operands or operands[0] not in ("BC", "DE", "HL", "SP")):
        fields["alu"] = ALU.index(mnemonic)
        mnemonic = "ALU"
        operands = operands or ["A"]
    first, second = (operands + ["-", "-"])[:2]
    fields.update(kind=INSN.index(mnemonic), first=OPERANDS.index(first),
                  second=OPERANDS.index(second), retire=int(mnemonic not in ("LOCK", "PREFIX")))
    return fields


def describe(name, value):
    if name == "sequence":
        return " ".join(MICRO[i] if i < len(MICRO) else str(i)
                        for i in ((value >> shift) & 31 for shift in range(0, 30, 5)))
    labels = {"kind": INSN, "first": OPERANDS, "second": OPERANDS,
              "alu": ALU, "condition": COND}.get(name)
    return labels[value] if labels and value < len(labels) else str(value)


def main():
    with open("docs/sm83.csv", newline="") as source:
        rows = {(r["page"], int(r["opcode"], 16)): r for r in csv.DictReader(source)}
    pending = {(page, op, f) for page in ("BASE", "CB") for op in range(256) for f in range(16)}
    keys = "kind first second alu cb vector condition taken flags retire length cycles sequence".split()
    branches = set()
    for line in subprocess.check_output([sys.argv[1]], text=True).splitlines():
        page_id, op, f, *values = map(int, line.split())
        page = ("BASE", "CB")[page_id]
        pending.remove((page, op, f))
        row = rows[page, op]
        actual = dict(zip(keys, values))
        for name, want in expected(row, f).items():
            got = actual[name]
            if got != want:
                sys.exit(f"FAIL {page} {op:02X} {row['asm']} F={f:01X}0 {name} "
                         f"expected={describe(name, want)} got={describe(name, got)}")
        if row["M_not_taken"]:
            branches.add((op, actual["taken"]))
    if pending or len(branches) != 32:
        sys.exit(f"FAIL missing={len(pending)} conditional paths={len(branches)}")
    print("PASS decoder 512 x 16 flags, 32 conditional paths")


if __name__ == "__main__":
    main()
