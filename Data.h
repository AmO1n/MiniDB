#pragma once
#include <string>
#include <vector>
using namespace std;

class DataFrame {
private:
    string folder;
public:
    DataFrame(string folder = ".");
    vector<string> names();
    string lookup(const string& tableName);
    bool exists(const string& tableName);
};
