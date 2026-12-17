#include "Data.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <system_error>
using namespace std;

namespace fs = std::filesystem;

static string toUpperCopy(string s) {
    transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}

static bool looksLikeTableName(const string& name) {
    if (name.empty() || !isalpha(static_cast<unsigned char>(name[0])))
        return false;
    for (unsigned char ch : name)
        if (!isalnum(ch))
            return false;
    return true;
}

DataFrame::DataFrame(string folder) : folder(folder) {
}

vector<string> DataFrame::names() {
    vector<string> result;
    error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec))
            continue;
        if (toUpperCopy(it->path().extension().string()) != ".SCHEMA")
            continue;
        string name = it->path().stem().string();
        if (looksLikeTableName(name))
            result.push_back(name);
    }
    sort(result.begin(), result.end(), [](const string& a, const string& b) {
        return toUpperCopy(a) < toUpperCopy(b);
    });
    return result;
}

string DataFrame::lookup(const string& tableName) {
    string wanted = toUpperCopy(tableName);
    for (const string& name : names())
        if (toUpperCopy(name) == wanted)
            return name;
    return "";
}

bool DataFrame::exists(const string& tableName) {
    return !lookup(tableName).empty();
}
