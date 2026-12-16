// Validates that every function discovered in the original disassembly has a
// mapping to an equivalent C++ source location, and that the referenced source
// files/symbols exist.
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

struct FuncKey {
    uint32_t base = 0, ip = 0;
    bool operator<(const FuncKey& o) const { return base != o.base ? base < o.base : ip < o.ip; }
};

static std::string trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) ++a;
    while (b > a && std::isspace((unsigned char)s[b - 1])) --b;
    return s.substr(a, b - a);
}

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : ".";
    std::string asmPath = root + "/re/oregon_annotated.asm";
    std::string mapPath = root + "/re/function_map.tsv";

    std::ifstream asmFile(asmPath);
    if (!asmFile) { std::fprintf(stderr, "cannot open %s\n", asmPath.c_str()); return 2; }
    std::set<FuncKey> asmFuncs;
    std::vector<FuncKey> asmInstructions;
    std::string line;
    while (std::getline(asmFile, line)) {
        unsigned b = 0, ip = 0;
        if (std::sscanf(line.c_str(), "0x%x:%x", &b, &ip) == 2) {
            asmInstructions.push_back({b, ip});
            if (line.find("; FUNC") != std::string::npos)
                asmFuncs.insert({b, ip});
        }
    }
    asmFuncs.insert({0, 0x010a}); // entry root

    std::ifstream mapFile(mapPath);
    if (!mapFile) { std::fprintf(stderr, "cannot open %s\n", mapPath.c_str()); return 2; }
    std::getline(mapFile, line); // header
    std::map<FuncKey, std::string> seen;
    std::map<std::string, int> statusCounts;
    std::vector<std::string> errors;
    int rows = 0;
    while (std::getline(mapFile, line)) {
        if (trim(line).empty()) continue;
        std::vector<std::string> cols;
        std::stringstream ss(line);
        std::string c;
        while (std::getline(ss, c, '\t')) cols.push_back(c);
        if (cols.size() < 7) { errors.push_back("malformed row: " + line); continue; }
        FuncKey key{(uint32_t)std::stoul(cols[0], nullptr, 0), (uint32_t)std::stoul(cols[1], nullptr, 0)};
        if (!seen.insert({key, cols[4]}).second)
            errors.push_back("duplicate mapping for " + cols[0] + ":" + cols[1]);
        ++rows;
        if (cols[3].empty() || cols[4].empty()) errors.push_back("empty target for " + cols[0] + ":" + cols[1]);
        statusCounts[cols[5]]++;
        // Verify source file and symbol token exist (also check matching .h).
        std::string path = root + "/" + cols[3];
        std::ifstream sf(path);
        if (!sf) { errors.push_back("missing source file " + cols[3]); continue; }
        std::string text((std::istreambuf_iterator<char>(sf)), std::istreambuf_iterator<char>());
        if (cols[3].size() > 4 && cols[3].substr(cols[3].size() - 4) == ".cpp") {
            std::ifstream hf(path.substr(0, path.size() - 4) + ".h");
            if (hf) text.append((std::istreambuf_iterator<char>(hf)), std::istreambuf_iterator<char>());
        }
        std::string sym = cols[4];
        size_t p = sym.rfind("::");
        std::string tok = p == std::string::npos ? sym : sym.substr(p + 2);
        if (!tok.empty() && text.find(tok) == std::string::npos)
            errors.push_back("symbol '" + tok + "' not found in " + cols[3]);
    }
    for (auto& f : asmFuncs) {
        if (!seen.count(f)) {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%#x:%#x", f.base, f.ip);
            errors.push_back(std::string("assembly function not mapped: ") + buf);
        }
    }
    for (auto& kv : seen) {
        if (!asmFuncs.count(kv.first)) {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%#x:%#x", kv.first.base, kv.first.ip);
            errors.push_back(std::string("mapping row not in disassembly: ") + buf);
        }
    }
    // Verify every decoded instruction belongs to a mapped function region.
    std::map<uint32_t, std::vector<uint32_t>> startsByBase;
    for (auto& f : asmFuncs) startsByBase[f.base].push_back(f.ip);
    for (auto& kv : startsByBase) std::sort(kv.second.begin(), kv.second.end());
    size_t orphanInstructions = 0;
    for (auto& ins : asmInstructions) {
        auto it = startsByBase.find(ins.base);
        if (it == startsByBase.end()) { ++orphanInstructions; continue; }
        auto ub = std::upper_bound(it->second.begin(), it->second.end(), ins.ip);
        if (ub == it->second.begin()) ++orphanInstructions;
    }
    if (orphanInstructions) {
        errors.push_back("instructions outside any mapped function: " + std::to_string(orphanInstructions));
    }
    if (!errors.empty()) {
        for (size_t i = 0; i < errors.size() && i < 30; ++i)
            std::fprintf(stderr, "AUDIT ERROR: %s\n", errors[i].c_str());
        std::fprintf(stderr, "%zu audit errors\n", errors.size());
        return 1;
    }
    std::printf("assembly audit: %zu/%zu functions mapped (%d rows, %zu instructions covered)\n",
                asmFuncs.size(), asmFuncs.size(), rows, asmInstructions.size());
    for (auto& kv : statusCounts)
        std::printf("  %s: %d\n", kv.first.c_str(), kv.second);
    return 0;
}
