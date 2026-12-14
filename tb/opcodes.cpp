// Independent CSV oracle shared by make check, test-cpu and test-decoder.
#include <algorithm>
#include <array>
#include <charconv>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using std::string;
using std::vector;
using std::runtime_error;

const vector<string> micro = {"-","F","X","D","L","H","I","RBC","WBC","RDE","WDE",
    "RHL","WHL","Ra16","Wa16","Ra8","Wa8","RC","WC","Wlo","Whi","SH","SL","PL","PH"};
const vector<string> conditions = {"NZ","Z","NC","C","-"};

int index(const vector<string>& names, const string& name) {
    auto pos = std::find(names.begin(), names.end(), name);
    if (pos == names.end()) throw runtime_error("unknown token: " + name);
    return pos - names.begin();
}

int number(const string& s, int base = 10) {
    int n;
    auto end = s.data() + s.size();
    auto parsed = std::from_chars(s.data(), end, n, base);
    if (parsed.ec != std::errc{} || parsed.ptr != end || n < 0)
        throw runtime_error("invalid number: " + s);
    return n;
}

// sm83.csv has one record per line, quoted assembly operands and empty trailing fields.
vector<string> fields(const string& line) {
    vector<string> out(1);
    bool quoted = false, closed = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (quoted && c == '"') {
            if (line[i+1] == '"') { out.back() += c; ++i; }
            else { quoted = false; closed = true; }
        } else if (!quoted && c == ',') {
            out.emplace_back();
            closed = false;
        } else if (closed) throw runtime_error("text after quoted field");
        else if (c == '"') {
            if (!out.back().empty()) throw runtime_error("unexpected quote");
            quoted = true;
        } else out.back() += c;
    }
    if (quoted || out.size() != 9) throw runtime_error("malformed CSV row");
    return out;
}

vector<int> path(const string& count, const string& sequence) {
    vector<int> result;
    std::istringstream input(sequence);
    for (string s; input >> s;) result.push_back(index(micro, s));
    if (result.empty() || result.size() > 6 || int(result.size()) != number(count) ||
        result.front() != 1 || std::count(result.begin(),result.end(),0))
        throw runtime_error("invalid M count or sequence: " + count + " " + sequence);
    return result;
}

struct Row {
    string page, hex, assembly, name, first, second;
    int code, length, condition = 4;
    bool flags;
    vector<int> yes, no;

    explicit Row(const vector<string>& f)
        : page(f[0]), hex(f[1]), assembly(f[2]), code(number(hex,16)),
          length(number(f[3])), flags(f[4] != "----"), yes(path(f[5],f[6])) {
        if ((page != "BASE" && page != "CB") || hex.size()!=2 || code>255 ||
            length<1 || length>3 || f[4].size()!=4)
            throw runtime_error("invalid instruction fields");
        std::istringstream in(assembly);
        in >> name;
        in >> std::ws;
        std::getline(in, first, ',');
        std::getline(in, second);
        if (name=="JR" || name=="JP" || name=="RET" || name=="CALL") {
            auto it = std::find(conditions.begin(),conditions.end(),first);
            if (it != conditions.end()) {
                condition = it-conditions.begin();
                first = second;
                second.clear();
            }
        }
        if (condition != 4) no = path(f[7],f[8]);
        else if (!f[7].empty() || !f[8].empty()) throw runtime_error("unexpected second path");
    }
    bool taken(int f) const {
        const bool outcomes[] = {!(f&128), bool(f&128), !(f&16), bool(f&16), true};
        return outcomes[condition];
    }
};

vector<Row> read_table(const string& file) {
    std::ifstream in(file);
    string line;
    vector<Row> rows;
    std::array<bool,512> seen{};
    if (!in) throw runtime_error("cannot open " + file);
    int n = 0;
    while (std::getline(in,line)) {
        ++n;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (n == 1) {
            if (line != "page,opcode,asm,bytes,ZNHC,M_taken,sequence,M_not_taken,sequence_not_taken")
                throw runtime_error("invalid CSV header");
            continue;
        }
        try {
            rows.emplace_back(fields(line));
            const Row& row = rows.back();
            int key = row.code + (row.page == "CB" ? 256 : 0);
            if (seen[key]) throw runtime_error("duplicate opcode");
            seen[key] = true;
        } catch (const std::exception& e) {
            throw runtime_error(file + ":" + std::to_string(n) + " " + line + " " + e.what());
        }
    }
    if (in.bad() || rows.size()!=512) throw runtime_error("expected 512 opcodes, got " + std::to_string(rows.size()));
    return rows;
}

void vectors(const Row& r) {
    if (r.name == "PREFIX") return;
    for (int f : {0,16,128,240}) {
        const auto& steps = r.taken(f) ? r.yes : r.no;
        std::cout << r.page << ' ' << r.code << ' ' << f << ' ' << r.taken(f)
                  << ' ' << r.length << ' ' << steps.size();
        for (int step : steps) std::cout << ' ' << step;
        std::cout << ' ' << r.assembly << '\n';
    }
}

void decoder(const vector<Row>& rows) {
    const vector<string> kinds = {"LOCK","PREFIX","NOP","STOP","HALT","DI","EI","LD","LDH",
        "ALU","INC","DEC","ADD","JR","JP","CALL","RET","RETI","RST","PUSH","POP"};
    const vector<string> operands = {"B","C","D","E","H","L","[HL]","A","BC","DE","HL","SP",
        "AF","[BC]","[DE]","[HL+]","[HL-]","n8","n16","e8","a16","[a16]","[a8]","[C]","SP+e8","-"};
    const vector<string> alu = {"ADD","ADC","SUB","SBC","AND","XOR","OR","CP","INC","DEC",
        "CPL","SCF","CCF","DAA","RLCA","RRCA","RLA","RRA","CB"};
    const vector<string> shifts = {"RLC","RRC","RL","RR","SLA","SRA","SWAP","SRL"};
    const vector<string> words = {"BC","DE","HL","SP"};
    const char* keys[] = {"kind","first","second","alu","cb","vector","condition","taken",
                          "flags","retire","length","cycles","sequence"};
    std::array<const Row*,512> table{};
    for (const auto& r : rows) table[r.code + (r.page=="CB" ? 256 : 0)] = &r;
    std::set<int> branches;
    for (int key=0; key<512; ++key) {
        const auto& r = *table[key];
        string name=r.name, a=r.first, b=r.second;
        int op=-1, cb=-1, rst=-1; // -1 denotes an unused DUT output
        if (r.page=="CB") {
            op = index(alu,"CB");
            if (std::find(shifts.begin(),shifts.end(),name)!=shifts.end()) cb=index(shifts,name);
            else {
                cb = 8*(1+index({"BIT","RES","SET"},name))+number(a);
                a=b; b.clear();
            }
            name="ALU";
        } else if (name.find("ILLEGAL_")==0) name="LOCK";
        else if (name=="STOP") a.clear();
        else if (name=="RST") { rst=number(a.substr(1),16); a.clear(); }
        else if (std::find(alu.begin(),alu.end(),name)!=alu.end() &&
                 std::find(words.begin(),words.end(),a)==words.end()) {
            op=index(alu,name);
            name="ALU";
            if (a.empty()) a="A";
        }
        for (int f=0; f<16; ++f) {
            bool taken = r.taken(f*16);
            const auto& steps = taken ? r.yes : r.no;
            if (!r.no.empty()) branches.insert(2*key+taken);
            int packed=0;
            for (size_t i=0; i<steps.size(); ++i) packed |= steps[i] << (5*i);
            const int expected[] = {index(kinds,name),index(operands,a.empty()?"-":a),
                index(operands,b.empty()?"-":b),op,cb,rst,r.condition,taken,r.flags,
                name!="LOCK" && name!="PREFIX",r.length,int(steps.size()),packed};
            string context = r.page+" "+r.hex+" "+r.assembly+" F="+string(1,"0123456789ABCDEF"[f])+"0";
            int page, code, flags;
            if (!(std::cin>>page>>code>>flags) || page!=key/256 || code!=r.code || flags!=f)
                throw runtime_error(context+" missing or out-of-order decoder output");
            for (size_t i=0; i<std::size(expected); ++i) {
                int got;
                if (!(std::cin>>got)) throw runtime_error(context+" truncated output");
                if (expected[i]>=0 && expected[i]!=got)
                    throw runtime_error(context+" "+keys[i]+" expected="+std::to_string(expected[i])+
                                        " got="+std::to_string(got));
            }
        }
    }
    string extra;
    if (std::cin>>extra || branches.size()!=32) throw runtime_error("decoder coverage mismatch");
    std::cout << "PASS decoder 512 x 16 flags, 32 conditional paths\n";
}
} // namespace

int main(int argc, char** argv) try {
    const auto rows = read_table(argc == 3 ? argv[2] : "docs/sm83.csv");
    string mode = argc > 1 ? argv[1] : "check";
    if (mode=="check") std::cout << "512 opcode entries OK\n";
    else if (mode=="vectors") for (const auto& row : rows) vectors(row);
    else if (mode=="decoder") decoder(rows);
    else throw runtime_error("expected check, vectors or decoder");
    return !std::cout;
} catch (const std::exception& e) {
    std::cerr << "FAIL " << e.what() << '\n';
    return 1;
}
