#pragma once
#include<map>
#include "Table.h"
#include <string>
#include <vector>




class Index {
private:
    Table* table;
    string columnName;
    string filename;
    string columnType;
    long long dataSize = -1;
    string lastError;
    map<string, vector<long long>> lookup;
    map<double, vector<long long>> numericLookup;
    bool isNumeric() const;
    void clear();
public:

    Index(Table* t, string column): table(t), columnName(column)

    {

        string base = t->getFile();
        size_t d = base.find_last_of('.');
        if (d!= string::npos) base = base.substr(0,d);
        filename = base + "_" + column + ".idx";
        columnType = table->getColumnType(columnName);
    }

    static bool usableOperator(const string& op);
    vector<long long> find(string value, string op);
    bool build();
    bool Save();
    bool Load();
    bool check();
    bool Drop();
    const string& error() const { return lastError; }

};
