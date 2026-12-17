#include "Table.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include "Index.h"
using namespace std;

static const string INDEX_HEADER = "MINIDB-INDEX 2";

static string upperOf(string s) {
    transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) {
            return static_cast<char>(toupper(c));
        });
    return s;
}

static long long fileSize(const string& path) {
    ifstream f(path, ios::binary | ios::ate);
    if (!f)
        return -1;
    return static_cast<long long>(f.tellg());
}

bool Index::isNumeric() const {
    string type = upperOf(columnType);
    return type == "INT" || type == "FLOAT";
}

void Index::clear() {
    lookup.clear();
    numericLookup.clear();
    dataSize = -1;
}

bool Index::usableOperator(const string& op) {
    return op == "=" || op == "<" || op == ">" || op == "<=" || op == ">=";
}

bool Index::build() {
    clear();

    int columnIndex = table->findColumn(columnName);

    if (columnIndex == -1) {
        lastError = "invalid index column";
        return false;
    }

    string type = upperOf(columnType);
    bool numeric = isNumeric();
    if (!numeric && type != "STRING") {
        lastError = "Invalid column type for index: " + columnType;
        return false;
    }

    ifstream input(table->getFile(), ios::binary);
    if (!input) {
        lastError = "cannot open table file";
        return false;
    }

    string line;
    long long offset = static_cast<long long>(input.tellg());

    while (getline(input, line)) {
        long long rowOffset = offset;
        offset = static_cast<long long>(input.tellg());

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        stringstream ss(line);
        vector<string> row;
        string k;

        while (ss >> k) {
            row.push_back(k);
        }

        if (row.empty())
            continue;

        if (columnIndex >= static_cast<int>(row.size())) {
            lastError = "invalid row structure";
            clear();
            return false;
        }

        string value = row[columnIndex];

        if (upperOf(value) == "NULL")
            continue;

        if (numeric) {
            try {
                size_t pos;
                double number = stod(value, &pos);
                if (pos != value.size())
                    throw invalid_argument("invalid number");
                numericLookup[number].push_back(rowOffset);
            }
            catch (...) {
                lastError = "invalid numeric value in index";
                clear();
                return false;
            }
        }
        else {
            lookup[value].push_back(rowOffset);
        }
    }

    if (input.bad()) {
        lastError = "Error while reading table file";
        clear();
        return false;
    }

    dataSize = fileSize(table->getFile());
    return true;
}


bool Index::Save() {
    string tempFilename = filename + ".tmp";
    ofstream output(tempFilename, ios::trunc);
    output.precision(15);

    if (!output) {
        lastError = "cannot save index file";
        return false;
    }

    output << INDEX_HEADER << " " << dataSize << endl;

    if (isNumeric()) {
        for (const auto& entry : numericLookup) {
            output << entry.first;
            for (long long offset : entry.second)
                output << " " << offset;
            output << endl;
        }
    }
    else {
        for (const auto& entry : lookup) {
            output << entry.first;
            for (long long offset : entry.second)
                output << " " << offset;
            output << endl;
        }
    }

    output.close();

    if (!output) {
        lastError = "Error: Failed while saving index file.";
        remove(tempFilename.c_str());
        return false;
    }

    remove(filename.c_str());
    if (rename(tempFilename.c_str(), filename.c_str()) != 0) {
        lastError = "Error: Could not replace index file.";
        remove(tempFilename.c_str());
        return false;
    }

    return true;
}


bool Index::Load() {
    clear();

    ifstream input(filename);
    if (!input) {
        lastError = "Could not open index file";
        return false;
    }

    string type = upperOf(columnType);
    bool numeric = isNumeric();
    if (!numeric && type != "STRING") {
        lastError = "Invalid column type for index: " + columnType;
        return false;
    }

    string header;
    stringstream hs;
    string magic, version;
    long long savedSize = -1;
    if (getline(input, header))
        hs.str(header);
    if (!(hs >> magic >> version >> savedSize) ||
        magic + " " + version != INDEX_HEADER) {
        lastError = "index file has an old or unknown format";
        return false;
    }

    if (savedSize != fileSize(table->getFile())) {
        lastError = "index is out of date with the data file";
        return false;
    }

    string line;
    while (getline(input, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        stringstream ss(line);
        string key;
        ss >> key;

        vector<long long> offsets;
        string token;
        while (ss >> token) {
            try {
                size_t pos;
                long long offset = stoll(token, &pos);
                if (pos != token.size() || offset < 0)
                    throw invalid_argument("invalid offset");
                offsets.push_back(offset);
            }
            catch (...) {
                lastError = "Invalid row position in index file: " + token;
                clear();
                return false;
            }
        }

        if (key.empty() || offsets.empty()) {
            lastError = "invalid index line: " + line;
            clear();
            return false;
        }

        if (numeric) {
            try {
                size_t pos;
                double numericKey = stod(key, &pos);
                if (pos != key.size())
                    throw invalid_argument("invalid key");
                numericLookup[numericKey] = offsets;
            }
            catch (...) {
                lastError = "invalid numeric index key: " + key;
                clear();
                return false;
            }
        }
        else {
            lookup[key] = offsets;
        }
    }

    if (input.bad()) {
        lastError = "Error while reading index file";
        clear();
        return false;
    }

    dataSize = savedSize;
    return true;
}


vector<long long> Index::find(string value, string op) {
    vector<long long> result;

    if (isNumeric()) {
        double target;

        try {
            target = stod(value);
        }
        catch (...) {
            return result;
        }

        auto first = numericLookup.begin();
        auto last = numericLookup.end();

        if (op == "=") {
            first = numericLookup.lower_bound(target);
            last = numericLookup.upper_bound(target);
        }
        else if (op == ">") {
            first = numericLookup.upper_bound(target);
        }
        else if (op == ">=") {
            first = numericLookup.lower_bound(target);
        }
        else if (op == "<") {
            last = numericLookup.lower_bound(target);
        }
        else if (op == "<=") {
            last = numericLookup.upper_bound(target);
        }
        else {
            return result;
        }

        for (auto it = first; it != last; ++it)
            result.insert(result.end(), it->second.begin(), it->second.end());
    }
    else {
        auto first = lookup.begin();
        auto last = lookup.end();

        if (op == "=") {
            first = lookup.lower_bound(value);
            last = lookup.upper_bound(value);
        }
        else if (op == ">") {
            first = lookup.upper_bound(value);
        }
        else if (op == ">=") {
            first = lookup.lower_bound(value);
        }
        else if (op == "<") {
            last = lookup.lower_bound(value);
        }
        else if (op == "<=") {
            last = lookup.upper_bound(value);
        }
        else {
            return result;
        }

        for (auto it = first; it != last; ++it)
            result.insert(result.end(), it->second.begin(), it->second.end());
    }

    sort(result.begin(), result.end());
    return result;
}


bool Index::check() {
    ifstream input(filename);
    return input.is_open();
}


bool Index::Drop() {
    if (!this->check()) {
        lastError = "No index has been added to this column";
        return false;
    }
    if (remove(this->filename.c_str()) != 0) {
        lastError = "Failed to delete index file";
        return false;
    }
    return true;
}
