#pragma once
#include "Column.h"
#include "Result.h"
#include <string>
#include <vector>
using namespace std;


class Table
{
private:
    string filename;
    string sch;
    vector<column> col;
    struct Condition {
        int columnIndex;
        string op;
        string value;
    };

public:

    Table(string file);
    int findColumn(string name);
    string getColumnType(string name) {
        int index = findColumn(name);

        if (index == -1)
            return "";

        return col[index].type;
    }
    static bool isValidColumnName(const string& name);
    static bool normalizeType(string& type);
    Result createSchema(const vector<column>& columns);
    bool loadSchema();
    vector<string> refreshIndexes();
    Result insert(string rq);
    Result Select();
    Result erase(string q);
    Result Filter(string q);
    Result Select(string rq);
    Result Update(string q);
    bool validateValue(string value, string type);
   vector<column>  getCol();
   bool parseWhere(
       string text,
       vector<Condition>& conditions,
       vector<string>& ops,
       string& error
   );
   bool evaluateConditions(
       const vector<string>& row,
       const vector<Condition>& conditions,
       const vector<string>& ops
   );
   Result alter(string rq);
   string getFile();
   string getSc();
};
string trim(const string& s);

size_t findKeyword(const string& upper, const string& keyword, size_t start = 0);




