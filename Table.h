
#include<map>
#include "Column.h"
#include <string>
#include <vector>
using namespace std;





class Table: Index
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
    void createSchema();
    void loadSchema();
    void insert(string rq);
    void Select();
    void erase(string q);
    void Filter(string q);
    void Select(string rq);
    void Update(string q);
    bool validateValue(string value, string type);
   vector<column>  getCol();
   bool parseWhere(
       string text,
       vector<Condition>& conditions,
       vector<string>& ops
   );
   bool evaluateConditions(
       const vector<string>& row,
       const vector<Condition>& conditions,
       const vector<string>& ops
   );
   void alter(string rq);
};
string trim(const string& s);


class Index  {
private:
    Table* table;
    string columnName;
    map<string, int> lookup;
public:
    Index(Table* t, string column);
    void build();
};



