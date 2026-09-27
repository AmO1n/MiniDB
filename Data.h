#include <string>
using namespace std;
#include <iostream>

class DataFrame {
private:
    string file;
public:
    DataFrame(string f);
    void View();
    void Add(string n);
    void Remove(string n);
};
bool findTable(string tableName, string file);