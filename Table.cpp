#include "Table.h"
#include"Index.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include<set>
#include <climits>
#include <limits>

bool isNum(string n);
bool isFloat(const std::string& text);
string trim(const string& s);
bool order(vector<vector<string>>& rows, string b, Table& table, bool descending, string& error);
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
    vector<string>& ops,
    string& error
) {
    conditions.clear();
    ops.clear();

    string upper = text;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    size_t start = 0;

    while (start < text.size()) {

        size_t andPos = findKeyword(upper, "AND", start);
        size_t orPos = findKeyword(upper, "OR", start);

        if (andPos == string::npos && orPos == string::npos) {
            string condition = text.substr(start);

            string op;
            size_t opPos = findOperator(condition, op);
            if (opPos == string::npos) {
                error = "invalid WHERE condition";
                return false;
            }

            string name = condition.substr(0, opPos);
            string value = condition.substr(opPos + op.size());
            name = trim(name);
            value = trim(value);


            int index = findColumn(name);
            if (index == -1) {
                error = "invalid identifier in WHERE: " + name;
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
                    error = "invalid WHERE value: " + value + " is not a valid INT";
                    return false;
                }

                if (colType == "FLOAT" && !isFloat(value)) {
                    error = "invalid WHERE value: " + value + " is not a valid FLOAT";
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
            error = "invalid WHERE condition";
            return false;
        }

        string name = condition.substr(0, opPos);
        string value = condition.substr(opPos + op.size());
        name = trim(name);
        value = trim(value);

        int index = findColumn(name);
        if (index == -1) {
            error = "invalid identifier in WHERE: " + name;
            return false;
        }

        if (op == "IS NULL" || op == "IS NOT NULL") {
            conditions.push_back({ index, op, "" });
        }
        else {
            string colType = trim(col[index].type);
            transform(colType.begin(), colType.end(), colType.begin(), ::toupper);
            if (colType == "INT" && !isNum(value)) {
                error = "invalid WHERE value: " + value + " is not a valid INT";
                return false;
            }
            if (colType == "FLOAT" && !isFloat(value)) {
                error = "invalid WHERE value: " + value + " is not a valid FLOAT";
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

  
    size_t isNotNull = findKeyword(upper, "IS NOT NULL");
    if (isNotNull != string::npos)
    {
        op = "IS NOT NULL";
        return isNotNull;
    }
    size_t isNull = findKeyword(upper, "IS NULL");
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

    if (t == "INT" || t == "FLOAT") {
        double a, b;
        try {
            a = stod(cellValue);
            b = stod(condValue);
        }
        catch (...) {
            return false;
        }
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

    try {
        long long v = stoll(n);
        return v >= INT_MIN && v <= INT_MAX;
    }
    catch (...) {
        return false;
    }
}

size_t findKeyword(const string& upper, const string& keyword, size_t start) {
    size_t pos = upper.find(keyword, start);
    while (pos != string::npos) {
        bool startsWord = pos == 0 || isspace((unsigned char)upper[pos - 1]);
        size_t end = pos + keyword.size();
        bool endsWord = end == upper.size() || isspace((unsigned char)upper[end]);
        if (startsWord && endsWord)
            return pos;
        pos = upper.find(keyword, pos + 1);
    }
    return string::npos;
}

static bool hasWhitespace(const string& s) {
    for (unsigned char c : s)
        if (isspace(c)) return true;
    return false;
}

static bool isNullValue(const string& s) {
    string u = s;
    transform(u.begin(), u.end(), u.begin(), ::toupper);
    return u == "NULL";
}

using namespace std;
Table::Table(string file)
{
    filename = file + ".db";
    sch = file + ".schema";
    loadSchema();
}

vector<string> Table::refreshIndexes() {
    vector<string> warnings;
    for (const auto& column : col) {
        Index idx(this, column.name);
        if (!idx.check())
            continue;
        if (!idx.build() || !idx.Save()) {
            warnings.push_back("warning: index on " + column.name +
                " could not be rebuilt and was removed (" + idx.error() + ")");
            idx.Drop();
        }
    }
    return warnings;
}

bool Table::isValidColumnName(const string& name) {
    if (name.empty() || !isalpha((unsigned char)name[0]))
        return false;
    for (unsigned char ch : name)
        if (!isalnum(ch) && ch != '_')
            return false;
    string u = name;
    transform(u.begin(), u.end(), u.begin(), ::toupper);
    return u != "NULL" && u != "AND" && u != "OR" && u != "IS" && u != "NOT";
}

bool Table::normalizeType(string& type) {
    string t = trim(type);
    transform(t.begin(), t.end(), t.begin(), ::tolower);
    if (t != "int" && t != "float" && t != "string")
        return false;
    type = t;
    return true;
}

Result Table::createSchema(const vector<column>& columns)
{
    if (columns.empty())
        return Result::failure("A table needs at least one column.");

    vector<column> checked;
    bool hasPrimaryKey = false;
    for (column c : columns) {
        if (c.name.empty())
            return Result::failure("Every column needs a name.");
        if (!isValidColumnName(c.name))
            return Result::failure("Invalid column name: " + c.name);
        for (const column& existing : checked) {
            string a = existing.name, b = c.name;
            transform(a.begin(), a.end(), a.begin(), ::toupper);
            transform(b.begin(), b.end(), b.begin(), ::toupper);
            if (a == b)
                return Result::failure("A column named " + c.name + " already exists");
        }
        if (!normalizeType(c.type))
            return Result::failure("Unknown type: " + c.type + ". Use int, float or string.");
        if (c.primarykey) {
            if (hasPrimaryKey)
                return Result::failure("Only one column can be the primary key.");
            hasPrimaryKey = true;
            c.notNull = true;
        }
        checked.push_back(c);
    }

    ofstream file(sch);
    if (!file.is_open())
        return Result::failure("Error: Could not create schema file.");

    col = checked;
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
    if (!file)
        return Result::failure("Error: Failed to write schema file.");

    return Result::success();
}
vector<column> Table::getCol() {
    return col;
}
bool order(vector<vector<string>>& rows, string b, Table& table, bool descending, string& error) {
    int inde = table.findColumn(b);

    if (inde == -1) {
        error = "Invalid identifier to sort with : " + b;
        return false;
    }

    vector<column> cp = table.getCol();
    string p = trim(cp[inde].type);
    transform(p.begin(), p.end(), p.begin(), ::toupper);
    bool numeric = (p == "INT" || p == "FLOAT");

    auto sortValue = [&](const vector<string>& row, double& number) {
        if (inde >= (int)row.size() || isNullValue(row[inde]))
            return false;
        if (!numeric)
            return true;
        try {
            number = stod(row[inde]);
            return true;
        }
        catch (...) {
            return false;
        }
    };

    stable_sort(rows.begin(), rows.end(),
        [&](const vector<string>& a, const vector<string>& b) {
            double na = 0, nb = 0;
            bool hasA = sortValue(a, na);
            bool hasB = sortValue(b, nb);
            if (!hasA || !hasB)
                return hasA && !hasB;
            if (numeric)
                return descending ? na > nb : na < nb;
            return descending ? a[inde] > b[inde] : a[inde] < b[inde];
        });
    return true;
}



Result Table:: insert(string rq) {
    if (!loadSchema())
        return Result::failure("schema file not found");
        
    if (rq.size() <= 7) {
        return Result::failure("invalid insert format");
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
        return Result::failure("Invalid number of values");
    }
    for (size_t i = 0; i < data.size(); i++) {
        data[i] = trim(data[i]);
        if (hasWhitespace(data[i])) {
            return Result::failure("invalid value \"" + data[i] + "\" for column " + col[i].name + ": values cannot contain spaces");
        }
        string upperValue = data[i];
        transform(upperValue.begin(), upperValue.end(), upperValue.begin(), ::toupper);
        if (upperValue == "NULL")
        {
            if (col[i].notNull)
            {
                return Result::failure("NOT NULL constraint violation on column " + col[i].name);
            }

            continue;
        }
        
        if (!validateValue(data[i], col[i].type))
        {
            return Result::failure("invalid value " + data[i] + " for coulmn " + col[i].name + " (expected " + col[i].type + ")");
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
                return Result::failure("primary key constraint violation");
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
    output << endl;
    output.close();

    Result result = Result::success("row inserted successfully");
    result.warnings = refreshIndexes();
    return result;
}
Result Table::Select() {
    if (!loadSchema())
        return Result::failure("schema file not found");
    ifstream input(filename);
    vector<vector<string>> rows;
    if (!input)
        return Result::withRows(rows);
    string line;
    while (getline(input, line)) {
        stringstream ss(line);
        vector<string> row;
        string value;
        while (ss >> value)
            row.push_back(value);
        rows.push_back(row);
    }
    return Result::withRows(rows);
}
Result Table::erase(string q) {
    if (!loadSchema())
        return Result::failure("schema file not found");
    string upper = q;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    size_t wherePos = findKeyword(upper, "WHERE");
    if (wherePos == string::npos) {
        return Result::failure("invalid delete syntax");
    }

    string whereClause = q.substr(wherePos + 5);

    vector<Condition> conditions;
    vector<string> ops;
    string error;
    if (!parseWhere(whereClause, conditions, ops, error))
        return Result::failure(error);


    string tempFile = filename + ".tmp";
    ifstream dataInput(filename);
    ofstream temp(tempFile);
    if (!dataInput.is_open() || !temp.is_open()) {
        return Result::failure("Error: Could not open data or temporary file.");
    }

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

    if (!deleted) {
        remove(tempFile.c_str());
        return Result::success("No rows matched");
    }

    remove(filename.c_str());
    rename(tempFile.c_str(), filename.c_str());
    Result result = Result::success("Execution Success : DELETE");
    result.warnings = refreshIndexes();
    return result;
}
Result Table::Filter(string q) {
    string upper = q;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);
    size_t wherePos = findKeyword(upper, "WHERE");
    size_t orderPos = findKeyword(upper, "ORDER BY");
    size_t limitPos = findKeyword(upper, "LIMIT");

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
            return Result::failure("invalid LIMIT value");
        }

        limit = stoi(limitText);

        if (limit < 0) {
            return Result::failure("LIMIT cannot be negative");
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

    string error;
    if (!parseWhere(c, conditions, ops, error))
        return Result::failure(error);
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
                    return Result::failure("invalid identifier in SELECT: " + colName);
                }
                indexes.push_back(found);
            }
        }

        bool useIndex = false;
        vector<long long> matchingOffsets;
        vector<string> warnings;

        if (conditions.size() == 1 && ops.empty() &&
            Index::usableOperator(conditions[0].op))
        {
            string columnName = col[conditions[0].columnIndex].name;

            Index idx(this, columnName);

            if (idx.check())
            {
                bool loaded = idx.Load();
                if (!loaded)
                    loaded = idx.build() && idx.Save();
                if (loaded) {
                    matchingOffsets = idx.find(conditions[0].value, conditions[0].op);
                    useIndex = true;
                }
                else {
                    warnings.push_back("warning: index on " + columnName +
                        " could not be used (" + idx.error() + "), read the whole table instead");
                }
            }
        }


        vector<vector<string>> rows;
        if (useIndex) {
            ifstream inp(filename, ios::binary);
            string data;
            for (long long offset : matchingOffsets) {
                inp.clear();
                inp.seekg(offset);
                if (!getline(inp, data))
                    continue;
                if (!data.empty() && data.back() == '\r')
                    data.pop_back();

                vector<string> h;
                stringstream ss(data);
                string t;

                while (ss >> t) {
                    h.push_back(t);
                }

                if (evaluateConditions(h, conditions, ops)) {
                    rows.push_back(h);
                }
            }
        }
        else {
            ifstream input(filename);
            string data;
            
            while (getline(input, data)) {
                vector<string> h;
                stringstream ss(data);
                string t;
                while (ss >> t) h.push_back(t);

                bool matches = evaluateConditions(h, conditions, ops);

                if (matches) {
                    rows.push_back(h);
                }
            }
            input.close();
        }

        if (orderPos != string::npos) {
            string error;
            if (!order(rows, orderColumn, *this, descending, error))
                return Result::failure(error);
        }
        size_t amount = rows.size();

        if (limit != -1 && limit <(int)amount) {
            amount = limit;
        }

        vector<vector<string>> selected;
        for (size_t i = 0; i < amount; i++)
        {
            vector<string> out;
            for (int sl : indexes) {
                if (sl < (int)rows[i].size())
                    out.push_back(rows[i][sl]);
            }
            selected.push_back(out);
        }

        Result result = Result::withRows(selected);
        result.warnings = warnings;
        return result;
}
bool Table::loadSchema() {
    col.clear();
    ifstream input(sch);
    if (!input)
        return false;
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
    return true;
}


Result Table::Select(string rq) {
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
            return Result::failure("invalid identifier to select: " + requested);

        }
        ind.push_back(found);
    }
            vector<vector<string>> rows;
            string line;
            while (getline(input, line)) {
                vector<string> h;
                stringstream ss(line);
                string tp;
                while (ss >> tp) {
                    h.push_back(tp);
                }

                vector<string> out;
                for (int index : ind) {
                    if (index < (int)h.size())
                        out.push_back(h[index]);
                }
                rows.push_back(out);
            }

            return Result::withRows(rows);
        }

Result Table::Update(string q) {
    if (!loadSchema())
        return Result::failure("schema file not found");
    if (q.size() <= 7)
        return Result::failure("invalid update syntax missing : SET");
    string t = q.substr(7);
    while (!t.empty() && isspace((unsigned char)t.front()))
        t.erase(t.begin());

    string upper = t;
    transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    size_t setPos = findKeyword(upper, "SET");
    size_t wherePos = findKeyword(upper, "WHERE");

    if (setPos == string::npos) {
        return Result::failure("invalid update syntax missing : SET");
    }
    if (wherePos == string::npos) {
        return Result::failure("invalid update syntax missing : WHERE");
    }
    if (wherePos < setPos) {
        return Result::failure("invalid update syntax : WHERE before SET");
    }

    string setCol = t.substr(0, setPos);
    setCol = trim(setCol);
    if (setCol.empty()) {
        return Result::failure("invalid SET syntax : missing column name");
    }

    int setColIdx = findColumn(setCol);
    if (setColIdx == -1) {
        return Result::failure("invalid identifier to update");
    }

    string setVal = t.substr(setPos + 3, wherePos - (setPos + 3));
    setVal = trim(setVal);
    if (setVal.empty()) {
        return Result::failure("invalid SET syntax : missing value");
    }
    if (hasWhitespace(setVal)) {
        return Result::failure("invalid value \"" + setVal + "\": values cannot contain spaces");
    }
    const column& target = col[setColIdx];
    bool setNull = isNullValue(setVal);
    if (setNull) {
        if (target.notNull) {
            return Result::failure("NOT NULL constraint violation on column " + target.name);
        }
        setVal = "NULL";
    }
    else if (!validateValue(setVal, target.type)) {
        return Result::failure("invalid data type. Expected " + target.type);
    }

    string whereClause = t.substr(wherePos + 5);

    vector<Condition> conditions;
    vector<string> ops;
    string error;
    if (!parseWhere(whereClause, conditions, ops, error))
        return Result::failure(error);

    ifstream input(filename);
    if (!input.is_open()) {
        return Result::failure("Error: Could not open data file.");
    }
    vector<vector<string>> rows;
    vector<bool> matches;
    string line;
    while (getline(input, line)) {
        stringstream ss(line);
        string val;
        vector<string> to;
        while (ss >> val) to.push_back(val);
        matches.push_back(setColIdx < (int)to.size() &&
            evaluateConditions(to, conditions, ops));
        rows.push_back(to);
    }
    input.close();

    size_t matchCount = count(matches.begin(), matches.end(), true);
    if (matchCount == 0) {
        return Result::success("No rows matched");
    }

    if (target.primarykey) {
        if (matchCount > 1) {
            return Result::failure("primary key constraint violation: " + to_string(matchCount) + " rows would get the same " + target.name);
        }
        for (size_t r = 0; r < rows.size(); r++) {
            if (!matches[r] && setColIdx < (int)rows[r].size() &&
                rows[r][setColIdx] == setVal) {
                return Result::failure("primary key constraint violation");
            }
        }
    }

    string tempFile = filename + ".tmp";
    ofstream temp(tempFile);
    if (!temp.is_open()) {
        return Result::failure("Error: Could not open temporary file.");
    }
    for (size_t r = 0; r < rows.size(); r++) {
        if (matches[r])
            rows[r][setColIdx] = setVal;
        for (size_t i = 0; i < rows[r].size(); ++i) {
            if (i > 0) temp << " ";
            temp << rows[r][i];
        }
        temp << endl;
    }
    temp.close();
    remove(filename.c_str());
    rename(tempFile.c_str(), filename.c_str());
    Result result = Result::success("Execution Success : UPDATE");
    result.warnings = refreshIndexes();
    return result;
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
    return false;
}
Result Table::alter(string rq) {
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
                return Result::failure("DEFAULT requires a value");
            }
        }

    }
   

    string upc = command;
    transform(upc.begin(), upc.end(), upc.begin(), ::toupper);

    if (upc != "ALTER") {
        return Result::failure("invalid ALTER operation");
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
            return Result::failure("Couldn't find this Column in table schema " + columnName);
        }

        if (col[index].primarykey) {
            return Result::failure("Couldn't drop this Column in table schema " + columnName + " primary key error ");
        }

        {
            Index idx(this, col[index].name);
            if (idx.check())
                idx.Drop();
        }

        string tempSchema = sch + ".tmp";
        ifstream in(sch);
        ofstream out(tempSchema);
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
        rename(tempSchema.c_str(), sch.c_str());

        string tempFile = filename + ".tmp";
        ifstream i(filename);
        ofstream o(tempFile);
        string li;
        vector<string> va;
        while (getline(i, li)) {
            va.clear();
            stringstream so(li);
            string k;
            while (so >> k) {
                va.push_back(k);
            }
            if (index < (int)va.size())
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
        rename(tempFile.c_str(), filename.c_str());
        col.erase(col.begin() + index);
        return Result::success("operation runs successfully");


    }
        else if (upo == "ADD") {
        if (columnName.empty() || columnType.empty()) {
            return Result::failure("invalid ALTER syntax");
        }
        string t = columnType;
        transform(t.begin(), t.end(), t.begin(), ::toupper);

        if (t != "INT" && t != "FLOAT" && t != "STRING") {
            return Result::failure("Unknown type");
        }
        if (findColumn(columnName) != -1) {
            return Result::failure("column already exists");
        }
        if (newNotNull && !hasDefault) {
            return Result::failure("NOT NULL column requires a DEFAULT value");
        }
        if (newPrimaryKey && !hasDefault) {
            return Result::failure("PRIMARY KEY column requires a DEFAULT value");
        }
        if (hasDefault && isNullValue(defaultValue) && (newNotNull || newPrimaryKey)) {
            return Result::failure("NOT NULL column cannot have a NULL default");
        }
        if (hasDefault && !isNullValue(defaultValue) &&
            !validateValue(defaultValue, columnType)) {
            return Result::failure("Invalid type for default behavior  ; expected " + columnType);
        }
        if (newPrimaryKey) {
            for (const column& c : col) {
                if (c.primarykey) {
                    return Result::failure("table already has a PRIMARY KEY (" + c.name + ")");
                }
            }
            ifstream check(filename);
            string existingRow;
            if (getline(check, existingRow)) {
                return Result::failure("Cannot add PRIMARY KEY to a table containing existing rows");
            }
        }

        {
            Index stale(this, columnName);
            if (stale.check())
                stale.Drop();
        }

            ofstream output(sch,ios::app);

            output << columnName << " " << columnType;

            if (newPrimaryKey)
                output << " PRIMARY KEY NOT NULL";
            else if (newNotNull)
                output << " NOT NULL";

            output << endl;

            output.close();
            string tempFile = filename + ".tmp";
            ifstream input(filename);
            ofstream utput(tempFile);
            string line;
            while (getline(input,line)) {
                utput << line << " " << fillValue << endl;
            }
            utput.close();
            input.close();
            remove(filename.c_str());
            rename(tempFile.c_str(), filename.c_str());
            column c;
            c.name = columnName;
            c.type = columnType;
            c.primarykey = newPrimaryKey;
            c.notNull = newNotNull || newPrimaryKey;
            col.push_back(c);
            return Result::success("operation runs successfully");
        }
        else {
            return Result::failure("invalid ALTER operation");
        }
 }
 string Table::getFile() {
     return filename;
 }
 string Table::getSc() {
     return sch;
 }
