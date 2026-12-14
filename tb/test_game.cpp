// Validate the homebrew replay without assuming both machines use the same RNG.
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace {
using namespace std;
using Board = array<int,25>;
constexpr int width=160, frame_size=width*144, frames=210;
enum Key { Right=1, Left=2, Up=4, Down=8, Start=128 };
struct Move { int start; Key key; int sample; };
constexpr Move moves[] = {
    {96,Left,110}, {114,Up,132}, {132,Right,150},
    {150,Down,169}, {168,Left,186}, {186,Up,210}
};

void generate() {
    array<char,frames> keys{};
    fill_n(keys.begin()+60,5,static_cast<char>(Start));
    for (auto move : moves) fill_n(keys.begin()+move.start,5,move.key);
    ofstream out("build/game.keys",ios::binary);
    out.exceptions(ios::failbit|ios::badbit);
    out.write(keys.data(),keys.size());
    out.close();
}

// Hash only distinct tiles. The fixed scratch file contains no user input paths.
string digest(const string& bytes) {
    const char* path = "build/game-sample.raw";
    ofstream out(path,ios::binary);
    out.exceptions(ios::failbit|ios::badbit);
    out.write(bytes.data(),bytes.size());
    out.close();
    FILE* cmd = popen("sha256sum build/game-sample.raw","r");
    if (!cmd) throw runtime_error("cannot start sha256sum");
    char result[128]{};
    bool ok = fgets(result,sizeof(result),cmd);
    int status = pclose(cmd);
    std::remove(path);
    if (!ok || status != 0) throw runtime_error("sha256sum failed");
    return string(result,64);
}

// SHA-256 of 24x24 cells captured from Gambatte.
const map<string,int> cells = {
    {"b4e6606ccf2672fe3da6318e80fb4edca16575371aed0fe9afac3de1666891fd",0},
    {"4219b36e9a0f607582fb2cfd49c34c8df13b1e4ad81ff7df79f7493119b99daf",2},
    {"4269fedcf94fe3b5093af72d5fb86a8bd8973ecc668ddff7c69ae3cbbdfe15b9",4},
    {"ec588f10e7957de99a80089464f2d602436c7128f61c18384d9c72eeefdc2f88",8},
    {"eb67db583ec1a2c3c2e68d8758bed1381c532bf8591222e8afc7e9d85946cbf5",16}
};

Board board(const string& video,int frame) {
    static map<string,int> cache;
    Board result{};
    int k=0;
    for (int y=8; y<128; y+=24) {
        for (int x=24; x<144; x+=24) {
            string tile;
            for (int row=0; row<24; ++row)
                tile.append(video,(frame-1)*frame_size+(y+row)*width+x,24);
            if (!cache.count(tile)) {
                auto hash = digest(tile);
                if (!cells.count(hash)) throw runtime_error("frame="+to_string(frame)+
                    " x="+to_string(x)+" y="+to_string(y)+" unknown cell "+hash);
                cache.emplace(tile,cells.at(hash));
            }
            result[k++] = cache.at(tile);
        }
    }
    return result;
}

Board slide(const Board& before,Key direction) {
    Board result{};
    for (int line=0; line<5; ++line) {
        auto index = [&](int i) {
            if (direction==Right || direction==Down) i=4-i;
            return direction==Left || direction==Right ? 5*line+i : 5*i+line;
        };
        int n=0, values[5]{};
        for (int i=0; i<5; ++i) if (int value=before[index(i)]) values[n++]=value;
        for (int i=0, dest=0; i<n; ++i) {
            int value=values[i];
            if (i+1<n && values[i+1]==value) value+=values[++i];
            result[index(dest++)]=value;
        }
    }
    return result;
}

void dump(const char* label,const Board& b) {
    cerr << label;
    for (int value : b) cerr << ' ' << value;
    cerr << '\n';
}

void check(const string& name,const string& path) {
    ifstream file(path,ios::binary);
    string video(frames*frame_size,0);
    if (!file.read(video.data(),video.size()) || file.peek()!=EOF)
        throw runtime_error("missing or wrong length: "+path);
    if (digest(video.substr(59*frame_size,frame_size)) !=
        "2863edea95b1807fd952ecd6b4420cb5a5efaacb8d4801c1f88fdb38fe48a289")
        throw runtime_error("frame=60 title mismatch");
    auto current=board(video,76);
    auto spawn=[](int n){ return n==2 || n==4; };
    if (count(current.begin(),current.end(),0)!=23 ||
        count_if(current.begin(),current.end(),spawn)!=2) {
        dump("initial",current);
        throw runtime_error("frame=76 invalid board");
    }
    int merges=0;
    for (auto move : moves) {
        auto expected=slide(current,move.key);
        auto actual=board(video,move.sample);
        int added=0;
        bool ok=expected!=current;
        for (size_t i=0; i<actual.size(); ++i) {
            if (actual[i]==expected[i]) continue;
            if (!expected[i] && spawn(actual[i])) ++added;
            else ok=false;
        }
        if (!ok || added!=1) {
            dump("before",current);
            dump("expected before spawn",expected);
            dump("actual",actual);
            throw runtime_error("frame="+to_string(move.sample)+" mask="+to_string(move.key));
        }
        merges+=count(expected.begin(),expected.end(),0)-count(current.begin(),current.end(),0);
        current=actual;
    }
    if (!merges) throw runtime_error("missing merge coverage");
    cout << "PASS " << name << " title, Start, 6 moves, " << merges << " merges\n";
}
} // namespace

int main(int argc,char** argv) try {
    if (argc==2 && std::string(argv[1])=="generate") generate();
    else if (argc==3) check(argv[1],argv[2]);
    else throw std::runtime_error("expected generate or NAME VIDEO");
} catch (const std::exception& e) {
    std::cerr << "FAIL " << (argc>1 ? argv[1] : "") << " " << e.what() << '\n';
    return 1;
}
