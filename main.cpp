
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
#include <cctype>
#include <limits>

#include "Column.h"
#include "Table.h"
#include "Data.h"
#include "Index.h"

using namespace std;


string trimCopy(const string& s) {
    const string whitespace = " \t\n\r";

    size_t first = s.find_first_not_of(whitespace);
    if (first == string::npos)
        return "";

    size_t last = s.find_last_not_of(whitespace);
    return s.substr(first, last - first + 1);
}

string upperCopy(string s) {
    transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) {
            return static_cast<char>(toupper(c));
        });

    return s;
}


bool isValidTableName(const string& name) {
    if (name.empty() || !isalpha(static_cast<unsigned char>(name[0]))) {
        cout << "Table names must start with a letter.\n";
        return false;
    }
    for (unsigned char ch : name) {
        if (!isalnum(ch)) {
            cout << "Table names may only contain letters and digits.\n";
            return false;
        }
    }
    if (upperCopy(name) == "TABLES") {
        cout << "\"tables\" is reserved. Choose another name.\n";
        return false;
    }
    return true;
}

bool readFromLine(string& tableName) {
    string line;

    while (true) {
        cout << "Enter FROM tableName (or EXIT):\n ";

        if (!getline(cin, line))
            return false;

        line = trimCopy(line);

        if (upperCopy(line) == "EXIT")
            return false;

        string upperLine = upperCopy(line);

        if (upperLine == "FROM" ||
            upperLine.rfind("FROM ", 0) == 0) {

            tableName = trimCopy(line.substr(4));

            if (!tableName.empty())
                return true;
        }

        cout << "Invalid syntax. Example: FROM tableName\n";
    }
}

void printResult(const Result& result) {
    if (result.hasRows) {
        for (const vector<string>& row : result.rows) {
            for (size_t i = 0; i < row.size(); i++) {
                if (i > 0)
                    cout << " ";
                cout << row[i];
            }
            cout << "\n";
        }
    }
    if (!result.message.empty())
        cout << result.message << "\n";
    for (const string& warning : result.warnings)
        cout << warning << "\n";
}

void printTableList(DataFrame& tables) {
    for (const string& name : tables.names())
        cout << name << "\n";
}

bool promptLine(const string& prompt, string& answer) {
    cout << prompt;
    if (!getline(cin, answer))
        return false;
    answer = trimCopy(answer);
    return true;
}

bool isYes(const string& answer) {
    string upper = upperCopy(answer);
    return upper == "YES" || upper == "Y";
}

bool promptSchema(vector<column>& columns) {
    columns.clear();
    cout << "Enter the data structure for the tables\n";

    bool hasPrimaryKey = false;
    string more;

    do {
        column c;
        c.primarykey = false;
        c.notNull = false;

        while (true) {
            if (!promptLine("name = ", c.name))
                return false;
            if (!Table::isValidColumnName(c.name)) {
                cout << "Column names must start with a letter and use only letters, digits and _\n";
                continue;
            }
            bool duplicate = false;
            for (const column& existing : columns)
                if (upperCopy(existing.name) == upperCopy(c.name))
                    duplicate = true;
            if (duplicate) {
                cout << "A column named " << c.name << " already exists\n";
                continue;
            }
            break;
        }

        while (true) {
            if (!promptLine("type (int, float, string) = ", c.type))
                return false;
            if (Table::normalizeType(c.type))
                break;
            cout << "Unknown type: " << c.type << ". Use int, float or string.\n";
        }

        if (!hasPrimaryKey) {
            string pk;
            if (!promptLine("primary key ? = ", pk))
                return false;
            c.primarykey = isYes(pk);
        }

        if (c.primarykey) {
            hasPrimaryKey = true;
            cout << "Primary keys set automatically to NOT Null\n";
            c.notNull = true;
        }
        else {
            string nn;
            if (!promptLine("Not null ? = ", nn))
                return false;
            c.notNull = isYes(nn);
        }

        columns.push_back(c);
        if (!promptLine("Add another column ?\n", more))
            return false;

    } while (isYes(more));

    return true;
}

bool createTableInteractive(const string& name) {
    vector<column> columns;
    if (!promptSchema(columns)) {
        cout << "Table creation failed.\n";
        return false;
    }

    Table table(name);
    Result result = table.createSchema(columns);
    if (!result.ok) {
        cout << result.message << "\n";
        cout << "Table creation failed.\n";
        return false;
    }

    cout << "Finished the table creation process.\n";
    return true;
}

void showCreateTableHelp() {
    cout << "\n========== CREATE TABLE HELP ==========\n";
    cout << "Create and register a new table.\n\n";
    cout << "1. Type YES when asked to add a table.\n";
    cout << "2. Enter a unique table name.\n";
    cout << "3. Follow the schema creation prompts.\n\n";
    cout << "HELP - Display this help.\n";
    cout << "EXIT - Return to the main menu.\n";
    cout << "=======================================\n\n";
}

void showDatabaseCommandsHelp() {
    cout << "\n========== DATABASE COMMANDS HELP ==========\n\n";

    cout << "DATA COMMANDS:\n";
    cout << "INSERT ...\n";
    cout << "SELECT *\n";
    cout << "SELECT * WHERE grade > 10\n";
    cout << "DELETE ...\n";
    cout << "UPDATE ...\n";
    cout << "ALTER ...\n\n";

    cout << "TABLE COMMAND:\n";
    cout << "DROP TABLE students\n\n";

    cout << "INDEX COMMANDS:\n";
    cout << "CREATE INDEX grade\n";
    cout << "FROM students\n\n";

    cout << "REBUILD INDEX grade\n";
    cout << "FROM students\n\n";

    cout << "DROP INDEX grade\n";
    cout << "FROM students\n\n";

    cout << "For table-specific commands, enter the FROM line\n";
    cout << "on the next line, for example: FROM students.\n";
    cout << "SELECT supports WHERE, ORDER BY and LIMIT\n";
    cout << "according to your Table implementation.\n\n";

    cout << "HELP - Display this help.\n";
    cout << "EXIT - Return to the main menu.\n";
    cout << "============================================\n\n";
}

void showSchemaHelp() {
    cout << "\n========== CREATE SCHEMA HELP ==========\n";
    cout << "Create the structure for a new table.\n\n";
    cout << "1. Enter a unique table name.\n";
    cout << "2. Follow the prompts from createSchema().\n";
    cout << "3. Define the columns and their properties.\n\n";
    cout << "Your schema implementation determines the\n";
    cout << "available data types and constraints.\n\n";
    cout << "HELP - Display this help.\n";
    cout << "EXIT - Return to the main menu.\n";
    cout << "========================================\n\n";
}


int main() {
    DataFrame tables;

    while (true) {
        cout << "\n========== MINI DATABASE ==========\n\n";
        cout << "  1. Create a Table\n";
        cout << "  2. Database Commands\n";
        cout << "  3. Create a Schema\n";
        cout << "  4. Exit\n";
        cout << "  Choose an option: ";

        string choiceLine;
        if (!getline(cin, choiceLine))
            break;

        choiceLine = trimCopy(choiceLine);

        if (choiceLine.empty()) {
            cout << "Invalid choice.\n";
            continue;
        }

        stringstream choiceStream(choiceLine);
        int choice;

        if (!(choiceStream >> choice) ||
            !(choiceStream >> ws).eof()) {
            cout << "Invalid choice. Enter 1, 2, 3 or 4.\n";
            continue;
        }

        switch (choice) {

            
        case 1: {
            cout << "\nCreate Table section\n";
            cout << " Additional options: \n HELP , EXIT \n ADD \n ";
            while (true) {
                

                string cmd;
                
                if (!getline(cin, cmd))
                    return 0;

                cmd = upperCopy(trimCopy(cmd));

                if (cmd == "HELP") {
                    showCreateTableHelp();
                    continue;
                }

                if (cmd == "EXIT")
                    break;

                if (cmd != "ADD") {
                    cout << "Please type ADD, HELP, or EXIT.\n";
                    continue;
                }
                cout << "DATABASE VIEW\n";
                printTableList(tables);
                cout << endl;
                cout << "Add a new table? (YES/NO): ";
                string answer;
                cout << "> ";
                if (!getline(cin, answer))
                    return 0;

                answer = upperCopy(trimCopy(answer));

                if (answer!= "YES") {
                    cout << "No table added.\n";
                    continue;
                }

                cout << "Type a name for the new table: ";
                string name;

                if (!getline(cin,name))
                    return 0;

                name = trimCopy(name);

                if (name.empty()) {
                    cout << "Table name cannot be empty.\n";
                    continue;
                }

                if (!isValidTableName(name))
                    continue;

                if (tables.exists(name)) {
                    cout << "That table already exists.\n";
                    continue;
                }
                cout << "Creating a schema for table "
                    << name << "...\n";

                createTableInteractive(name);
            }

            break;
        }

        case 2: {
            while (true) {
                cout << "\nDB>\n ";
                cout << "Additional options: \n HELP\n EXIT \n";
                string rq;
                if (!getline(cin, rq))
                    return 0;

                rq = trimCopy(rq);

                if (rq.empty())
                    continue;

                string upperRq = upperCopy(rq);

                if (upperRq == "HELP") {
                    showDatabaseCommandsHelp();
                    continue;
                }

                if (upperRq == "EXIT") {
                    cout << "Leaving the database commands.\n";
                    break;
                }

                
                stringstream commandStream(rq);
                string cmd;
                commandStream >> cmd;
                cmd = upperCopy(cmd);

               
                if (upperRq.rfind("DROP TABLE", 0) == 0) {
                    if (upperRq.size() > 10 &&
                        !isspace(static_cast<unsigned char>(
                            upperRq[10]))) {
                        cout << "Invalid DROP TABLE syntax.\n";
                        continue;
                    }

                    string tableName =
                        trimCopy(rq.substr(10));

                    if (tableName.empty()) {
                        cout << "Missing table name.\n";
                        continue;
                    }

                    string registered = tables.lookup(tableName);
                    if (registered.empty()) {
                        cout << "Table not found: "
                            << tableName << '\n';
                        continue;
                    }

                    {
                        Table table(registered);
                        for (const column& c : table.getCol()) {
                            Index index(&table, c.name);
                            if (index.check())
                                index.Drop();
                        }
                        remove(table.getFile().c_str());
                        remove(table.getSc().c_str());
                    }


                    cout << "Table " << registered << " and its files were deleted.\n";
                    cout << "Updated table list:\n";
                    printTableList(tables);

                    continue;
                }

                
                if (upperRq.rfind("DROP INDEX", 0) == 0) {
                    if (upperRq.size() > 10 &&
                        !isspace(static_cast<unsigned char>(
                            upperRq[10]))) {
                        cout << "Invalid DROP INDEX syntax.\n";
                        continue;
                    }

                    string columnName =
                        trimCopy(rq.substr(10));

                    if (columnName.empty()) {
                        cout << "Missing index column name.\n";
                        continue;
                    }

                    string tableName;
                    if (!readFromLine(tableName))
                        continue;

                    string registered = tables.lookup(tableName);
                    if (registered.empty()) {
                        cout << "Table not found: "
                            << tableName << '\n';
                        continue;
                    }

                    Table table(registered);

                    if (table.findColumn(columnName) == -1) {
                        cout << "Column not found: "
                            << columnName << '\n';
                        continue;
                    }

                    Index index(&table, columnName);

                    if (index.Drop()) {
                        cout << "Index dropped successfully.\n";
                    }
                    else {
                        cout << index.error() << "\n";
                        cout << "Failed to drop index.\n";
                    }

                    continue;
                }

                
                string tableName;

                if (!readFromLine(tableName))
                    continue;

                string registered = tables.lookup(tableName);
                if (registered.empty()) {
                    cout << "Table does not exist: "
                        << tableName << '\n';
                    continue;
                }

                Table table(registered);
                
                
            if (cmd == "INSERT") {
                    printResult(table.insert(rq));
                }


                else if (cmd == "SELECT") {
                    size_t wherePos = findKeyword(upperRq, "WHERE");
                    size_t orderPos = findKeyword(upperRq, "ORDER BY");
                    size_t limitPos = findKeyword(upperRq, "LIMIT");

                    if (wherePos != string::npos ||
                        orderPos != string::npos ||
                        limitPos != string::npos) {
                        printResult(table.Filter(rq));
                    }
                    else if (upperRq == "SELECT *") {
                        printResult(table.Select());
                    }
                    else {
                        printResult(table.Select(rq));
                    }
                }


                else if (cmd == "DELETE") {
                    printResult(table.erase(rq));
                }


                else if (cmd == "UPDATE") {
                    printResult(table.Update(rq));
                }


                else if (cmd == "ALTER") {
                    printResult(table.alter(rq));
                }

               
                else if (cmd == "CREATE") {
                    if (upperRq.rfind("CREATE INDEX", 0) != 0 ||
                        (upperRq.size() > 12 &&
                            !isspace(static_cast<unsigned char>(
                                upperRq[12])))) {
                        cout << "Invalid CREATE INDEX syntax.\n";
                        continue;
                    }

                    string columnName =
                        trimCopy(rq.substr(12));

                    if (columnName.empty()) {
                        cout << "Missing index column name.\n";
                        continue;
                    }

                    if (table.findColumn(columnName) == -1) {
                        cout << "Column not found: "
                            << columnName << '\n';
                        continue;
                    }

                    Index index(&table, columnName);

                    if (index.check()) {
                        cout << "Index already exists.\n";
                    }
                    else if (index.build()) {
                        if (index.Save()) {
                            cout << "Index created successfully.\n";
                        }
                        else {
                            cout << index.error() << "\n";
                            cout << "Failed to save index.\n";
                        }
                    }
                    else {
                        cout << index.error() << "\n";
                        cout << "Index creation failed.\n";
                    }
                }

               
                else if (cmd == "REBUILD") {
                    if (upperRq.rfind("REBUILD INDEX", 0) != 0 ||
                        (upperRq.size() > 13 &&
                            !isspace(static_cast<unsigned char>(
                                upperRq[13])))) {
                        cout << "Invalid REBUILD INDEX syntax.\n";
                        continue;
                    }

                    string columnName =
                        trimCopy(rq.substr(13));

                    if (columnName.empty()) {
                        cout << "Missing index column name.\n";
                        continue;
                    }

                    if (table.findColumn(columnName) == -1) {
                        cout << "Column not found: "
                            << columnName << '\n';
                        continue;
                    }

                    Index index(&table, columnName);

                    if (!index.check()) {
                        cout << "No index on " << columnName
                            << ". Use CREATE INDEX first.\n";
                    }
                    else if (index.build() && index.Save()) {
                        cout << "Index rebuilt successfully.\n";
                    }
                    else {
                        cout << index.error() << "\n";
                        cout << "Index rebuild failed.\n";
                    }
                }

                
                else {
                    cout << "invalid command: " << rq << '\n';
                    cout << "Type HELP to see available commands.\n";
                }
            }

            break;
        }

        case 3: {
            while (true) {
                cout << "\nCreate Schema section\n";
                cout << "Enter a table name\n HELP\n EXIT:\n ";

                string name;
                if (!getline(cin, name))
                    return 0;

                name = trimCopy(name);
                string upperName = upperCopy(name);

                if (upperName == "HELP") {
                    showSchemaHelp();
                    continue;
                }

                if (upperName == "EXIT")
                    break;

                if (name.empty()) {
                    cout << "Table name cannot be empty.\n";
                    continue;
                }

                if (!isValidTableName(name))
                    continue;

                if (tables.exists(name)) {
                    cout << "That table already exists. "
                        << "Choose another name.\n";
                    continue;
                }

                createTableInteractive(name);
            }

            break;
        }

              
        case 4:
            cout << "Quitting the database.\n";
            return 0;

        default:
            cout << "Invalid choice. Enter 1, 2, 3 or 4.\n";
        }
    }

    return 0;
}
