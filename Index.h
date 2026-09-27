#include<map>
#include "Table.h"

#include <string>
#include <vector>
using namespace std;



class Index {
private:
    Table* table;
    string columnName;
    map<string, int> lookup;
public:
    Index(Table* t, string column);
    void build();
};
