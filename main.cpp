#include<iostream>
#include<fstream>
#include<string>
#include<sstream>
#include<cstdio>
#include<cstring>
#include<vector>
#include <algorithm>
#include <cctype>
#include"Column.h"
#include"Table.h"
#include"Data.h"
#include <limits>
using namespace std;

int main() {
    cout << "Mini DATABASE" << endl;
    DataFrame tables("tables.db");
    cout << "database view" << endl;
    tables.View();
    bool l = true;
    while (l) {
        cout << "Add a new table ?  ";
        string answer;
        cin >> answer;
        if (!(answer == "yes" || answer == "YES")) {
            l = false;
            break;
        }
        else {
            cout << "Give a name for the new table" << endl;
            string name;
            cin >> name;
            while (name == "" || findTable(name, "tables.db")) {
                cout << "invalid input, cannot set an empty name or an existing name" << endl;
                cin >> name;
            }
            tables.Add(name);
            cout << "Creat a new schema for the table " << endl;
            Table table(name);
            table.createSchema();


        }
    }




    cout << "Create a new schema ? for a certain table ?" << endl;
    string pp;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    getline(cin, pp);
    string tn;
    int h = 0;
    ;
    getline(cin, tn);
    if (pp == "yes") {
        while (h == 0) {
            if (findTable(tn, "tables.db") == false) {

                tables.Add(tn);
                Table newTable(tn);
                newTable.createSchema();

                h = 1;
                break;
            }
            else {
                cout << "invalid table name , noy found in data base" << endl;
                getline(cin, tn);
            }
        }
    }

    bool yp = true;
    while (yp) {
        cout << "Choose an option : " << endl;
        cout << "INSERT , SELECT , DELETE , UPDATE , ALTER , EXIT + FROM TABLE NAME" << endl;
        string rq;
        if (!getline(cin, rq))
            break;

        if (rq.empty())
            continue;

        string cmd = rq.substr(0, rq.find(' '));
        transform(cmd.begin(), cmd.end(), cmd.begin(), ::toupper);

        if (cmd == "EXIT") {
            yp = false;
            cout << "Quitting the DB interface" << endl;
            continue;
        }
        if (cmd == "DROP") {
            string ff = rq.substr(0,10);
            transform(ff.begin(), ff.end(), ff.begin(), ::toupper);
            if (ff=="DROP TABLE") {
                string dp = rq.substr(10);
                dp = trim(dp);
                if (dp.empty()) {
                    cout << "invalid drop syntax : missing table name" << endl;
                    continue;
                }
                else if (findTable(dp, "tables.db")) {
                    tables.Remove(dp);
                    cout << "DATABASE updated structre" << endl;
                    tables.View();
                    continue;
                }
                else {
                    cout << "Couldn't find this table : " << dp << endl;
                   
                }
            }
            else
            {
               cout << "Invalid drop syntax" << endl;
            }
            
            
        }

        string ft;
        bool wrong = true;
        while (wrong) {
            if (!getline(cin, ft)) break;
            string ftUpper = ft;
            transform(ftUpper.begin(), ftUpper.end(), ftUpper.begin(), ::toupper);
            if (ftUpper.substr(0, 4) == "FROM") {
                wrong = false;
            }
            else {
                cout << "invalid table name or finding table syntax" << endl;
            }
        }

        string f = rq;
        transform(f.begin(), f.end(), f.begin(), ::toupper);

        string tableName = trim(ft.substr(4));
        if (!findTable(tableName, "tables.db")) {
            cout << "table does not exist" << endl;
            continue;
        }

        Table taby(tableName);

        if (cmd == "INSERT") {
            taby.insert(rq);
        }
        else if (cmd == "SELECT") {
            size_t pos = f.find("WHERE");
            size_t orderPos = f.find("ORDER BY");
            size_t limitPos = f.find("LIMIT");
            if (pos != string::npos || orderPos != string::npos || limitPos != string::npos) {
                taby.Filter(rq);
            }
            else if (f == "SELECT *") {
                taby.Select();
            }
            else {
                taby.Select(rq);
            }
        }
        else if (cmd == "DELETE") taby.erase(rq);
        else if (cmd == "UPDATE") taby.Update(rq);
        else if (cmd == "ALTER") taby.alter(rq);
        else { cout << "invalid request" << endl; }

    }
}