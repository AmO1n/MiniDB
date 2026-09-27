#pragma once
#include <string>
using namespace std;
struct column
{
    string name;
    string type;
    bool primarykey;
    bool notNull;
};