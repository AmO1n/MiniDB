#include "Table.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>

bool isNum(string n);
bool isFloat(const std::string& text);
string trim(const string& s);
void order(vector<vector<string>>& rows, string b, Table& table, bool descending);
size_t findOperator(const string& cond, string& op);
bool evaluateCondition(const string& cellValue, const string& op, const string& condValue, const string& type);

int Table::findColumn(string name) {
    name = trim(name);

    string upperName = name;
    transform(upperName.begin(), upperName.end(),
        upperName.begin(), ::toupper);

    for (size_t i = 0; i < col.size(); i++) {
        string colName = col[i].name;

        transform(colName.begin(), colName.end(),
            colName.begin(), ::toupper);

        if (colName == upperName)
            return (int)i;
    }

    return -1;
}


bool Table::parseWhere(
    string text,
    vector<Condition>& conditions,
    vector<string>& ops
) {
    conditions.clear();
    ops.clear();

    string upper = text;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    size_t start = 0;

    while (start < text.size()) {

        size_t andPos = upper.find("AND", start);
        size_t orPos = upper.find("OR", start);

        if (andPos == string::npos && orPos == string::npos) {
            string condition = text.substr(start);

            string op;
            size_t opPos = findOperator(condition, op);
            if (opPos == string::npos) {
                cout << "invalid WHERE condition" << endl;
                return false;
            }

            string name = condition.substr(0, opPos);
            string value = condition.substr(opPos + op.size());
            name = trim(name);
            value = trim(value);


            int index = findColumn(name);
            if (index == -1) {
                cout << "invalid identifier in WHERE: " << name << endl;
                return false;
            }
            if (op == "IS NULL" || op == "IS NOT NULL") {
                conditions.push_back({ index, op, "" });
            }
            else {
                string colType = trim(col[index].type);
                transform(colType.begin(), colType.end(),
                    colType.begin(), ::toupper);

                if (colType == "INT" && !isNum(value)) {
                    cout << "invalid WHERE value: " << value
                        << " is not a valid INT" << endl;
                    return false;
                }

                if (colType == "FLOAT" && !isFloat(value)) {
                    cout << "invalid WHERE value: " << value
                        << " is not a valid FLOAT" << endl;
                    return false;
                }

                conditions.push_back({ index, op, value });
            }


            break;
        }

        size_t pos;
        string logicOp;

        if (orPos != string::npos && (andPos == string::npos || orPos < andPos)) {
            pos = orPos;
            logicOp = "OR";
        }
        else {
            pos = andPos;
            logicOp = "AND";
        }

        string condition = text.substr(start, pos - start);

        string op;
        size_t opPos = findOperator(condition, op);
        if (opPos == string::npos) {
            cout << "invalid WHERE condition" << endl;
            return false;
        }

        string name = condition.substr(0, opPos);
        string value = condition.substr(opPos + op.size());
        name = trim(name);
        value = trim(value);

        int index = findColumn(name);
        if (index == -1) {
            cout << "invalid identifier in WHERE: " << name << endl;
            return false;
        }

        if (op == "IS NULL" || op == "IS NOT NULL") {
            conditions.push_back({ index, op, "" });
        }
        else {
            string colType = trim(col[index].type);
            transform(colType.begin(), colType.end(), colType.begin(), ::toupper);
            if (colType == "INT" && !isNum(value)) {
                cout << "invalid WHERE value: " << value << " is not a valid INT" << endl;
                return false;
            }
            if (colType == "FLOAT" && !isFloat(value)) {
                cout << "invalid WHERE value: " << value << " is not a valid FLOAT" << endl;
                return false;
            }
            conditions.push_back({ index, op, value });
        }

        ops.push_back(logicOp);
        start = pos + logicOp.size();
    }

    return true;
}

bool Table::evaluateConditions(
    const vector<string>& row,
    const vector<Condition>& conditions,
    const vector<string>& ops

) {


    if (conditions.empty())
        return true;

    bool result = true;

    for (size_t i = 0; i < conditions.size(); i++) {
        int index = conditions[i].columnIndex;

        bool current = index < (int)row.size() && evaluateCondition(row[index], conditions[i].op, conditions[i].value, col[index].type);

        if (i == 0) {
            result = current;
        }
        else if (ops[i - 1] == "AND") {
            result = result && current;
        }
        else if (ops[i - 1] == "OR") {
            result = result || current;
        }
    }

    return result;
}

size_t findOperator(const string& cond, string& op) {
    string upper = cond;
    transform(upper.begin(), upper.end(),upper.begin(), ::toupper);

  
    size_t isNotNull = upper.find("IS NOT NULL");
    if (isNotNull != string::npos)
    {
        op = "IS NOT NULL";
        return isNotNull;
    }
    size_t isNull = upper.find("IS NULL");
    if (isNull != string::npos)
    {
        op = "IS NULL";
        return isNull;
    }
    for (size_t i = 0; i < cond.size(); i++) {
        char ch = cond[i];
        if (ch == '!' && i + 1 < cond.size() && cond[i + 1] == '=') { op = "!="; return i; }
        if (ch == '<' && i + 1 < cond.size() && cond[i + 1] == '=') { op = "<="; return i; }
        if (ch == '>' && i + 1 < cond.size() && cond[i + 1] == '=') { op = ">="; return i; }
        if (ch == '<') { op = "<";  return i; }
        if (ch == '>') { op = ">";  return i; }
        if (ch == '=') { op = "=";  return i; }
    }
    return string::npos;
}
bool evaluateCondition(const string& cellValue, const string& op, const string& condValue, const string& type) {
    string upperCell = cellValue;
    transform(upperCell.begin(), upperCell.end(), upperCell.begin(), ::toupper);
    if (op == "IS NULL")
        return upperCell == "NULL";
    if (op == "IS NOT NULL")
        return upperCell != "NULL";

    if (upperCell == "NULL")
        return false;

    string t = trim(type);
    transform(t.begin(), t.end(), t.begin(), ::toupper);

    if (t == "INT") {
        int a = stoi(cellValue);
        int b = stoi(condValue);
        if (op == "=")  return a == b;
        if (op == "!=") return a != b;
        if (op == "<")  return a < b;
        if (op == ">")  return a > b;
        if (op == "<=") return a <= b;
        if (op == ">=") return a >= b;
    }
    else if (t == "FLOAT") {
        float a = stof(cellValue);
        float b = stof(condValue);
        if (op == "=")  return a == b;
        if (op == "!=") return a != b;
        if (op == "<")  return a < b;
        if (op == ">")  return a > b;
        if (op == "<=") return a <= b;
        if (op == ">=") return a >= b;
    }
    else {
        if (op == "=")  return cellValue == condValue;
        if (op == "!=") return cellValue != condValue;
        if (op == "<")  return cellValue < condValue;
        if (op == ">")  return cellValue > condValue;
        if (op == "<=") return cellValue <= condValue;
        if (op == ">=") return cellValue >= condValue;
    }
    return false;
}

bool isNum(string n) {
    if (n.empty())
        return false;

    size_t start = 0;

    if (n[0] == '-') {
        start = 1;
    }

    if (start == n.size())
        return false;

    for (size_t i = start; i < n.size(); i++) {
        if (!isdigit((unsigned char)n[i])) {
            return false;
        }
    }

    return true;
}

using namespace std;
Table::Table(string file)
{
    filename = file + ".db";
    sch = file + ".schema";
    loadSchema();
}

void Table::createSchema()
{
    col.clear();
    ofstream file(sch);

    cout << "Enter the data structure for the tables" << endl;

    

    string o;

    do



    {
        column c;

        cout << "name = ";
        cin >> c.name;

        cout << "type = ";
        cin >> c.type;

        string pk;
        cout << "primary key ? = ";
        cin >> pk;
        c.primarykey = (pk == "yes" || pk == "YES");
        if (c.primarykey)
        {
            cout << "Primary keys set automatically to NOT Null" << endl;
            c.notNull = true;
        }
        else {
            string nn;
            cout << "Not null ? = ";
            cin >> nn;
            c.notNull = (nn == "yes" || nn == "YES");
        }
        
        

        col.push_back(c);
        cout << "Add another column ?" << endl;
        cin >> o;

    } while (o == "yes");

    for (const column& c : col)
    
    {
        file << c.name << " " << c.type;

        if (c.primarykey) {
            file << " PRIMARY KEY";
            file << " NOT NULL";
        }
        else {
            if (c.notNull)
                file << " NOT NULL";
        }


        file << endl;
    }

    file.close();
}
vector<column> Table::getCol() {
    return col;
}
void order(vector<vector<string>>& rows, string b, Table& table, bool descending) {
    int inde = table.findColumn(b);

    if (inde == -1) {
        cout << "Invalid identifier to sort with : " << b << endl;
        return;
    }

    vector<column> cp = table.getCol();
    string p = trim(cp[inde].type);
    transform(p.begin(), p.end(), p.begin(), ::toupper);

    if (p == "INT") {
        for (size_t ii = 0; ii < rows.size(); ii++) {
            int min = ii;
            for (size_t j = ii + 1; j < rows.size(); j++) {
                if (!descending) {
                    if (stoi(rows[j][inde]) <= stoi(rows[min][inde])) { min = j; }
                }
                else {
                    if (stoi(rows[j][inde]) >= stoi(rows[min][inde])) { min = j; }
                }
            }
            swap(rows[ii], rows[min]);
        }
    }
    else if (p == "FLOAT") {
        for (size_t ii = 0; ii < rows.size(); ii++) {
            int min = ii;
            for (size_t j = ii + 1; j < rows.size(); j++) {
                if (!descending) {
                    if (stof(rows[j][inde]) <= stof(rows[min][inde])) { min = j; }
                }
                else {
                    if (stof(rows[j][inde]) >= stof(rows[min][inde])) { min = j; }
                }
            }
            swap(rows[ii], rows[min]);
        }
    }
    else {
        for (size_t i = 0; i < rows.size(); i++) {
            int min = i;
            for (size_t j = i + 1; j < rows.size(); j++) {
                if (!descending) {
                    if (rows[j][inde] <= rows[min][inde]) { min = j; }
                }
                else {
                    if (rows[j][inde] >= rows[min][inde]) { min = j; }
                }
            }
            swap(rows[i], rows[min]);
        }
    }
}



void Table:: insert(string rq) {
    if (rq.size() <= 7) {
        cout << "invalid insert format" << endl;
        return;
    }
    vector<string> data;
   
    rq = rq.substr(7);
    stringstream ss(rq);
    string line;
    while (getline(ss, line, ','))
    {
        data.push_back(line);
    }
    if (data.size() != col.size()) {
        cout << "Invalid number of values" << endl;
        return;
    }
    for (size_t i = 0; i < data.size(); i++) {
        data[i] = trim(data[i]);
        string upperValue = data[i];
        transform(upperValue.begin(), upperValue.end(), upperValue.begin(), ::toupper);
        if (upperValue == "NULL")
        {
            if (col[i].notNull)
            {
                cout << "NOT NULL constraint violation on column " << col[i].name << endl;
                return;
            }

            continue;
        }
        
        if (!validateValue(data[i], col[i].type))
        {
            cout << "invalid value " << data[i]
            << " for coulmn " << col[i].name
            << " (expected " << col[i].type<< ")"<< endl;
            
            return;
        }

    }
    int primaryKeyIndex = -1;
    for (size_t i = 0; i < col.size(); i++) {
        if (col[i].primarykey) {
            primaryKeyIndex = (int)i;
            break;
        }
    }
   
    if (primaryKeyIndex!=-1)
    {
        ifstream input(filename);
        string line;

        while (getline(input, line)) {
            stringstream ss(line);
            vector<string> row;
            string value;
           

            while (ss >> value) {
                row.push_back(value);
            }
           

            if (primaryKeyIndex < (int)row.size() && row[primaryKeyIndex] == data[primaryKeyIndex])
            {
                cout << "primary key constraint violation" << endl;
                return;
            }

            
        }
           
        input.close();
        
        
    }

    ofstream output(filename, ios::app);
    for (size_t i = 0; i < data.size(); i++)
    {
        output << data[i];
        if (i < data.size() - 1)
            output << " ";
    }
    cout << "row inserted successfully" << endl;
    output << endl;
    output.close();

}
void Table::Select() {
    ifstream input(filename);
    string line;
    while (getline(input, line)) {
        cout << line << endl;
    }
    input.close();
}
void Table::erase(string q) {
    string upper = q;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    size_t wherePos = upper.find("WHERE");
    if (wherePos == string::npos) {
        cout << "invalid delete syntax" << endl;
        return;
    }

    string whereClause = q.substr(wherePos + 5);

    vector<Condition> conditions;
    vector<string> ops;
    if (!parseWhere(whereClause, conditions, ops)) return;

    ifstream dataInput(filename);
    ofstream temp("temp.db");

    string data;
    bool deleted = false;

    while (getline(dataInput, data)) {
        stringstream ss(data);
        string t;
        vector<string> row;
        while (ss >> t) row.push_back(t);

        bool matches = evaluateConditions(row, conditions, ops);

        if (matches) {
            deleted = true;
        }
        else {
            temp << data << endl;
        }
    }

    dataInput.close();
    temp.close();

    if (deleted)
        cout << "Execution Success : DELETE" << endl;
    else
        cout << "No rows matched" << endl;

    remove(filename.c_str());
    rename("temp.db", filename.c_str());
}
void Table::Filter(string q) {
    string upper = q;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    size_t wherePos = upper.find("WHERE");
    size_t orderPos = upper.find("ORDER BY");
    size_t limitPos = upper.find("LIMIT");
   
    int limit = -1;

    if (limitPos != string::npos) {
        string limitText = q.substr(limitPos + 5);

        while (!limitText.empty() &&
            isspace((unsigned char)limitText.front()))
            limitText.erase(limitText.begin());

        while (!limitText.empty() &&
            isspace((unsigned char)limitText.back()))
            limitText.pop_back();

        if (!isNum(limitText)) {
            cout << "invalid LIMIT value" << endl;
            return;
        }

        limit = stoi(limitText);

        if (limit < 0) {
            cout << "LIMIT cannot be negative" << endl;
            return;
        }
    }
    string orderColumn = "";
    bool descending = false;

    if (orderPos != string::npos) {
        size_t orderEnd = q.size();
        if (limitPos != string::npos && limitPos > orderPos)
            orderEnd = limitPos;

        orderColumn = q.substr(orderPos + 8, orderEnd - (orderPos + 8));

        while (!orderColumn.empty() && isspace((unsigned char)orderColumn.front()))
            orderColumn.erase(orderColumn.begin());
        while (!orderColumn.empty() && isspace((unsigned char)orderColumn.back()))
            orderColumn.pop_back();

        string ocUpper = orderColumn;
        transform(ocUpper.begin(), ocUpper.end(), ocUpper.begin(), ::toupper);

        if (ocUpper.size() >= 4 && ocUpper.substr(ocUpper.size() - 4) == "DESC") {
            descending = true;
            orderColumn = orderColumn.substr(0, orderColumn.size() - 4);
        }
        else if (ocUpper.size() >= 3 && ocUpper.substr(ocUpper.size() - 3) == "ASC") {
            descending = false;
            orderColumn = orderColumn.substr(0, orderColumn.size() - 3);
        }

        
        while (!orderColumn.empty() && isspace((unsigned char)orderColumn.back()))
            orderColumn.pop_back();
    }


    vector<Condition> conditions;
    vector<string> ops;

   if (wherePos != string::npos) {
    string c;

    size_t cEnd = q.size();

    if (orderPos != string::npos && orderPos > wherePos)
        cEnd = orderPos;

    if (limitPos != string::npos &&
        limitPos > wherePos &&
        limitPos < cEnd)
        cEnd = limitPos;

    c = q.substr(wherePos + 5, cEnd - (wherePos + 5));

    if (!parseWhere(c, conditions, ops))
        return;
}

    size_t lkEnd = q.size();
    if (wherePos != string::npos)
        lkEnd = wherePos;
    else if (orderPos != string::npos)
        lkEnd = orderPos;
    else if (limitPos != string::npos)
        lkEnd = limitPos;
        string lk = q.substr(6, lkEnd - 6);
        transform(lk.begin(), lk.end(), lk.begin(), ::toupper);
        while (!lk.empty() && isspace((unsigned char)lk.front())) lk.erase(lk.begin());
        while (!lk.empty() && isspace((unsigned char)lk.back()))  lk.pop_back();
        vector<int> indexes;
        if (lk == "*") {
            for (size_t i = 0; i < col.size(); i++) {
                indexes.push_back(i);
            }
        }
        else {
            stringstream ls(lk);
            string colName;
            while (getline(ls, colName, ',')) {
                while (!colName.empty() && isspace((unsigned char)colName.front())) colName.erase(colName.begin());
                while (!colName.empty() && isspace((unsigned char)colName.back()))  colName.pop_back();
                transform(colName.begin(), colName.end(), colName.begin(), ::toupper);

                int found = -1;
                for (size_t i = 0; i < col.size(); i++) {
                    string cu = col[i].name;
                    transform(cu.begin(), cu.end(), cu.begin(), ::toupper);
                    if (cu == colName) { found = i; break; }
                }
                if (found == -1) {
                    cout << "invalid identifier in SELECT: " << colName << endl;
                    return;
                }
                indexes.push_back(found);
            }
        }


        ifstream input(filename);
        string data;
        vector<vector<string>> rows;
        while (getline(input, data)) {
            vector<string> h;
            stringstream ss(data);
            string t;
            while (ss >> t) h.push_back(t);

            bool matches = evaluateConditions(h,conditions,ops);

            if (matches) {
                rows.push_back(h);
            }
        }
        input.close();

        if (orderPos != string::npos) {
            order(rows, orderColumn, *this,descending);
        }
        size_t amount = rows.size();

        if (limit != -1 && limit <(int)amount) {
            amount = limit;
        }

        for (size_t i = 0; i < amount; i++)
        {
            for (int sl : indexes) {
                if (sl < (int)rows[i].size())
                    cout << rows[i][sl] << " ";
            }
            cout << endl;
        }

    
}
void Table::loadSchema() {
    ifstream input(sch);
    if (!input)
    {
        cout << "schema file not found" << endl;
        return;
    }
    string line;
    while (getline(input, line)) {
        column x;
        x.primarykey = false;
        x.notNull = false;

        stringstream ss(line);

        ss >> x.name;
        ss >> x.type;

        string word;

        while (ss >> word)
        {
            if (word == "PRIMARY")
            {
                string next;
                ss >> next;

                if (next == "KEY") {
                    x.primarykey = true;
                    x.notNull = true;
                }
            }
            else if (word == "NOT")
            {
                string next1;
                ss >> next1;

                if (next1 == "NULL")
                    x.notNull = true;
            }
        }

        col.push_back(x);
    }

    input.close();
}


void Table::Select(string rq) {
    ifstream input(filename);
    string up = rq;
    transform(up.begin(), up.end(), up.begin(), ::toupper);
    string t = up.substr(6);
    while (!t.empty() && isspace((unsigned char)t.front())) {
        t.erase(t.begin());
    }
    stringstream ss(t);
    string requested;
    vector<int> ind;
    while (getline(ss, requested, ',')) {

        while (!requested.empty() && isspace((unsigned char)requested.front())) requested.erase(requested.begin());
        while (!requested.empty() && isspace((unsigned char)requested.back())) requested.pop_back();
        int found = -1;
        for (int i = 0; i < col.size(); i++)
        {
            string v = col[i].name;
            transform(v.begin(), v.end(), v.begin(), ::toupper);
            if (v == requested)
            {
                found = i;
                break;
            }
        }
        if (found == -1) {
            cout << "invalid identifier to select: " << requested << endl;
            return;

        }
        ind.push_back(found);
    }
            string line;
            while (getline(input, line)) {
                vector<string> h;
                stringstream ss(line);
                string tp;
                while (ss >> tp) {
                    h.push_back(tp);
                }

                for (int index : ind) {
                    if (index < h.size()){
                
                    cout << h.at(index) << " ";
                }
            }
                cout << endl;
                
            }


        }

void Table::Update(string q) {
    string t = q.substr(7);
    while (!t.empty() && isspace((unsigned char)t.front()))
        t.erase(t.begin());

    string upper = t;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    size_t setPos = upper.find("SET");
    size_t wherePos = upper.find("WHERE");

    if (setPos == string::npos) {
        cout << "invalid update syntax missing : SET" << endl;
        return;
    }
    if (wherePos == string::npos) {
        cout << "invalid update syntax missing : WHERE" << endl;
        return;
    }
    if (wherePos < setPos) {
        cout << "invalid update syntax : WHERE before SET" << endl;
        return;
    }

    string setCol = t.substr(0, setPos);
    setCol = trim(setCol);
    if (setCol.empty()) {
        cout << "invalid SET syntax : missing column name" << endl;
        return;
    }

    int setColIdx = findColumn(setCol);
    if (setColIdx == -1) {
        cout << "invalid identifier to update" << endl;
        return;
    }

    string setVal = t.substr(setPos + 3, wherePos - (setPos + 3));
    setVal = trim(setVal);
    if (setVal.empty()) {
        cout << "invalid SET syntax : missing value" << endl;
        return;
    }
    if (!validateValue(setVal, col[setColIdx].type)) {
        cout << "invalid data type. Expected " << col[setColIdx].type << endl;
        return;
    }

    string whereClause = t.substr(wherePos + 5);

    vector<Condition> conditions;
    vector<string> ops;
    if (!parseWhere(whereClause, conditions, ops)) return;

    ifstream input(filename);
    ofstream temp("temp.db");

    string line;
    bool updated = false;
    while (getline(input, line)) {
        stringstream ss(line);
        string val;
        vector<string> to;
        while (ss >> val) to.push_back(val);

        if (evaluateConditions(to, conditions, ops)) {
            to[setColIdx] = setVal;
            updated = true;
        }

        stringstream s7;
        for (size_t i = 0; i < to.size(); ++i) {
            s7 << to[i];
            if (i < to.size() - 1) s7 << " ";
        }
        temp << s7.str() << endl;
    }

    if (updated)
        cout << "Execution Success : UPDATE" << endl;
    else
        cout << "No rows matched" << endl;

    input.close();
    temp.close();

    remove(filename.c_str());
    rename("temp.db", filename.c_str());
}


bool isFloat(const std::string& text) {
    try {
        size_t pos;
        std::stod(text, &pos);
        return pos == text.size(); 
    }
    catch (...) {
        return false;
    }
}

string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");
    if (start == string::npos) return "";
    return s.substr(start, end - start + 1);
}

bool Table::validateValue(string value, string type) {
    if (value.empty()) return false;
    string t = trim(type);
    transform(t.begin(), t.end(), t.begin(), ::toupper);
    
    if (t == "INT") {

        return isNum(value);
    }
    else if (t=="FLOAT") {
        return isFloat(value);
    }
    else if(t=="STRING") {
        return true;
    }
    else {
        cout << "Unknown type" << endl;
        return false;
    }
    
}
void Table::alter(string rq) {
    stringstream ss(rq);

    string command;
    string operation;
    string columnName;
    string columnType;
    ss >> command;
    ss >> operation;
    ss >> columnName;
    ss >> columnType;
    bool newPrimaryKey = false;
    bool newNotNull = false;

    string defaultValue;
    bool hasDefault = false;

    string option;

    while (ss >> option) {
        transform(option.begin(), option.end(), option.begin(), ::toupper);
        if (option == "PRIMARY")
        {
            string nexty;
            ss >> nexty;
            transform(nexty.begin(), nexty.end(), nexty.begin(), ::toupper);
            if (nexty == "KEY") {
                newPrimaryKey = true;
            }


        }
        if (option == "NOT")
        {
            string nexty;
            ss >> nexty;
            transform(nexty.begin(), nexty.end(), nexty.begin(), ::toupper);
            if (nexty == "NULL") {
                newNotNull = true;
            }


        }
        if (option == "DEFAULT")
        {
            if (ss >> defaultValue) {
                hasDefault = true;
            }
            else {
                cout << "DEFAULT requires a value" << endl;
                return;
            }
        }

    }
   

    string upc = command;
    transform(upc.begin(), upc.end(), upc.begin(), ::toupper);

    if (upc != "ALTER") {
        cout << "invalid ALTER operation" << endl;
        return;
    }
    string fillValue;
    if (hasDefault) {
        fillValue = defaultValue;

    }
    else {
        fillValue = "NULL";
    }
    string upo = operation;
    transform(upo.begin(), upo.end(), upo.begin(), ::toupper);

   

    if (upo == "DROP") {
        
        int index = findColumn(columnName);

        if (index == -1) {
            cout << "Couldn't find this Column in table schema "
                << columnName << endl;
            return;
        }

        if (col[index].primarykey) {
            cout << "Couldn't drop this Column in table schema "<< columnName << " primary key error " << endl;
            return;
        }
        ifstream in(sch);
        ofstream out("temp.schema");
        string m;
        int currentIndex = 0;
        while (getline(in, m)) {
            if (currentIndex != index) {
                out << m << endl;
            }
            currentIndex++;
        }
        out.close();
        in.close();
        remove(sch.c_str());
        rename("temp.schema", sch.c_str());

        ifstream i(filename);
        ofstream o("temp.db");
        string li;
        vector<string> va;
        while (getline(i, li)) {
            va.clear();
            stringstream so(li);
            string k;
            while (so >> k) {
                va.push_back(k);
            }
            va.erase(va.begin() + index);
            for (size_t x = 0; x < va.size(); x++)
            {
                if (x > 0)
                    o << " ";

                o << va[x];
            }

            o << endl;
            

        }
        o.close();
        i.close();
        remove(filename.c_str());
        rename("temp.db", filename.c_str());
        col.erase(col.begin() + index);
        cout << "operation runs successfully" << endl;


    }
        else if (upo == "ADD") {
        if (newNotNull && !hasDefault) {
            cout << "NOT NULL column requires a DEFAULT value" << endl;
            return;
        }
        if (newPrimaryKey && !hasDefault) {
            cout << "PRIMARY KEY column requires a DEFAULT value" << endl;
            return;
        }
        if (hasDefault && !validateValue(defaultValue, columnType)) {
            cout << "Invalid type for default behavior  ; expected " << columnType << endl;
            return;
        }
        if (findColumn(columnName) != -1) {
            cout << "column already exists" << endl;
            return;
        }

        int index = findColumn(columnName);
        
       
        if (columnName.empty() || columnType.empty()) {
            cout << "invalid ALTER syntax" << endl;
            return;
        }
        string t = columnType;
        transform(t.begin(), t.end(), t.begin(), ::toupper);

        if (t != "INT" && t != "FLOAT" && t != "STRING") {
            cout << "Unknown type" << endl;
            return;
        }



            ofstream output(sch,ios::app);

            output << columnName << " " << columnType;

            if (newPrimaryKey)
                output << " PRIMARY KEY NOT NULL";
            else if (newNotNull)
                output << " NOT NULL";

            output << endl;

            output.close();
            vector<string> existingValues;
            if (newPrimaryKey) {
                ifstream check(filename);
                string existingRow;

                if (getline(check, existingRow)) {
                    cout << "Cannot add PRIMARY KEY to a table containing existing rows" << endl;
                    return;
                }

                check.close();
            }
            ifstream input(filename);
            ofstream utput("temp.db");
            string line;
            while (getline(input, line)) {
               
                if (newPrimaryKey) {
                    for (const string& value : existingValues) {
                        if (value == fillValue) {
                            cout << "PRIMARY KEY value would not be unique" << endl;
                            input.close();
                            utput.close();
                            remove("temp.db");
                            return;
                        }
                    }

                    existingValues.push_back(fillValue);
                }
                utput << line << " " << fillValue << endl;
            }
            utput.close();
            input.close();
            remove(filename.c_str());
            rename("temp.db", filename.c_str());
            column c;
            c.name = columnName;
            c.type = columnType;
            c.primarykey = newPrimaryKey;
            c.notNull = newNotNull;
            col.push_back(c);
            cout << "operation runs successfully" << endl;
        }
        else {
            cout << "invalid ALTER operation" << endl;
            return;
        }

 }
 string Table::getFile() {
     return filename;
 }
 string Table::getSc() {
     return sch;
 }
