#pragma once
#include <string>
#include <vector>
using namespace std;

struct Result {
    bool ok = true;
    string message;
    vector<string> warnings;
    bool hasRows = false;
    vector<vector<string>> rows;

    static Result success(const string& message = "") {
        Result r;
        r.message = message;
        return r;
    }

    static Result failure(const string& message) {
        Result r;
        r.ok = false;
        r.message = message;
        return r;
    }

    static Result withRows(const vector<vector<string>>& rows) {
        Result r;
        r.hasRows = true;
        r.rows = rows;
        return r;
    }
};
