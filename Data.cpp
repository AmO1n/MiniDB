#include"Data.h"
using namespace std;
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>

DataFrame::DataFrame(string f) {
    file = f;
}
void DataFrame::View() {
    ifstream input(file);
    string line;
    while (getline(input, line)) {
        cout << line << endl;
    }
    input.close();
}

bool findTable(string tableName, string file) {
    ifstream input(file);
   
    string line;
    while (getline(input, line)) {
        if (line == tableName) {
            return true;
        }
    }
    input.close();
    return false;

}
void DataFrame::Add(string n){
    ofstream input(file , ios::app);
    input << n <<endl;
 }

void DataFrame:: Remove(string n) {
    ofstream output("temp.db",ios::app);
    ifstream input(file);
    string line;
    while (getline(input,line)) {
        if (line != n){
            output << line << endl;
        }
    }
    output.close();
    input.close();
    remove(file.c_str());
    rename("temp.db", file.c_str());

        
}
