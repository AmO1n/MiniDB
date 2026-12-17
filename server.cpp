#include <iostream>
#include <mutex>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>

#include "httplib.h"
#include "json.hpp"

#include "Column.h"
#include "Table.h"
#include "Data.h"
#include "Index.h"
#include "Result.h"

using namespace std;
using json = nlohmann::json;

static const string TABLE_NAME = "([A-Za-z][A-Za-z0-9]*)";
static const string COLUMN_NAME = "([A-Za-z][A-Za-z0-9_]*)";
static mutex dbMutex;

static string upperOf(string s) {
    transform(s.begin(), s.end(), s.begin(),
        [](unsigned char c) { return static_cast<char>(toupper(c)); });
    return s;
}

static bool isValidTableName(const string& name, string& error) {
    if (name.empty() || !isalpha(static_cast<unsigned char>(name[0]))) {
        error = "Table names must start with a letter.";
        return false;
    }
    for (unsigned char ch : name) {
        if (!isalnum(ch)) {
            error = "Table names may only contain letters and digits.";
            return false;
        }
    }
    if (upperOf(name) == "TABLES") {
        error = "\"tables\" is reserved. Choose another name.";
        return false;
    }
    return true;
}

static json resultToJson(const Result& result) {
    json body;
    body["ok"] = result.ok;
    body["message"] = result.message;
    body["warnings"] = result.warnings;
    if (result.hasRows)
        body["rows"] = result.rows;
    return body;
}

static void sendJson(httplib::Response& res, int status, const json& body) {
    res.status = status;
    res.set_content(body.dump(), "application/json");
}

static void sendOk(httplib::Response& res, const string& message) {
    sendJson(res, 200, json{ {"ok", true}, {"message", message}, {"warnings", json::array()} });
}

static void sendError(httplib::Response& res, int status, const string& message) {
    sendJson(res, status, json{ {"ok", false}, {"message", message}, {"warnings", json::array()} });
}

static void sendResult(httplib::Response& res, const Result& result) {
    sendJson(res, result.ok ? 200 : 400, resultToJson(result));
}

template <typename Handler>
static httplib::Server::Handler guarded(Handler handler) {
    return [handler](const httplib::Request& req, httplib::Response& res) {
        lock_guard<mutex> lock(dbMutex);
        try {
            handler(req, res);
        }
        catch (const json::exception& e) {
            sendError(res, 400, string("Invalid request body: ") + e.what());
        }
        catch (const exception& e) {
            sendError(res, 500, string("Internal error: ") + e.what());
        }
    };
}

static Result runCommand(Table& table, const string& command) {
    string upper = upperOf(command);
    string cmd = upper.substr(0, upper.find(' '));

    if (cmd == "INSERT")
        return table.insert(command);

    if (cmd == "SELECT") {
        bool filtered = findKeyword(upper, "WHERE") != string::npos ||
            findKeyword(upper, "ORDER BY") != string::npos ||
            findKeyword(upper, "LIMIT") != string::npos;
        if (filtered)
            return table.Filter(command);
        if (upper == "SELECT *")
            return table.Select();
        return table.Select(command);
    }

    if (cmd == "DELETE")
        return table.erase(command);
    if (cmd == "UPDATE")
        return table.Update(command);
    if (cmd == "ALTER")
        return table.alter(command);

    return Result::failure("Unknown command: " + cmd +
        ". Use INSERT, SELECT, DELETE, UPDATE or ALTER.");
}

static bool findIndexColumn(Table& table, const string& requested,
    httplib::Response& res, string& columnName) {
    int index = table.findColumn(requested);
    if (index == -1) {
        sendError(res, 404, "Column not found: " + requested);
        return false;
    }
    columnName = table.getCol()[index].name;
    return true;
}

static void registerRoutes(httplib::Server& svr) {
    svr.Get("/api/tables", guarded([](const httplib::Request&, httplib::Response& res) {
        DataFrame tables;
        sendJson(res, 200, json{ {"ok", true}, {"tables", tables.names()} });
    }));

    svr.Get("/api/tables/" + TABLE_NAME, guarded([](const httplib::Request& req, httplib::Response& res) {
        string name = DataFrame().lookup(req.matches[1].str());
        if (name.empty())
            return sendError(res, 404, "Table not found: " + req.matches[1].str());

        Table table(name);
        json columns = json::array();
        for (const column& c : table.getCol()) {
            Index index(&table, c.name);
            columns.push_back({
                {"name", c.name},
                {"type", c.type},
                {"primaryKey", c.primarykey},
                {"notNull", c.notNull},
                {"indexed", index.check()}
            });
        }
        sendJson(res, 200, json{ {"ok", true}, {"name", name}, {"columns", columns} });
    }));

    svr.Post("/api/tables", guarded([](const httplib::Request& req, httplib::Response& res) {
        json body = json::parse(req.body);
        string name = trim(body.value("name", ""));

        string error;
        if (!isValidTableName(name, error))
            return sendError(res, 400, error);
        if (DataFrame().exists(name))
            return sendError(res, 409, "That table already exists.");
        if (!body.contains("columns") || !body["columns"].is_array())
            return sendError(res, 400, "\"columns\" must be a list of columns.");

        vector<column> columns;
        for (const json& item : body["columns"]) {
            column c;
            c.name = trim(item.value("name", ""));
            c.type = item.value("type", "");
            c.primarykey = item.value("primaryKey", false);
            c.notNull = item.value("notNull", false);
            columns.push_back(c);
        }

        Table table(name);
        Result result = table.createSchema(columns);
        if (result.ok) {
            result.message = "Table " + name + " created.";
        }
        sendResult(res, result);
    }));

    svr.Delete("/api/tables/" + TABLE_NAME, guarded([](const httplib::Request& req, httplib::Response& res) {
        string name = DataFrame().lookup(req.matches[1].str());
        if (name.empty())
            return sendError(res, 404, "Table not found: " + req.matches[1].str());

        {
            Table table(name);
            for (const column& c : table.getCol()) {
                Index index(&table, c.name);
                if (index.check())
                    index.Drop();
            }
            remove(table.getFile().c_str());
            remove(table.getSc().c_str());
        }
        sendOk(res, "Table " + name + " and its files were deleted.");
    }));

    svr.Post("/api/query", guarded([](const httplib::Request& req, httplib::Response& res) {
        json body = json::parse(req.body);
        string requested = body.value("table", "");
        string command = trim(body.value("command", ""));

        string name = DataFrame().lookup(requested);
        if (name.empty())
            return sendError(res, 404, "Table not found: " + requested);
        if (command.empty())
            return sendError(res, 400, "Missing command.");

        Table table(name);
        sendResult(res, runCommand(table, command));
    }));

    string indexPath = "/api/tables/" + TABLE_NAME + "/indexes/" + COLUMN_NAME;

    svr.Post(indexPath, guarded([](const httplib::Request& req, httplib::Response& res) {
        string name = DataFrame().lookup(req.matches[1].str());
        if (name.empty())
            return sendError(res, 404, "Table not found: " + req.matches[1].str());

        Table table(name);
        string columnName;
        if (!findIndexColumn(table, req.matches[2].str(), res, columnName))
            return;

        Index index(&table, columnName);
        if (index.check())
            return sendError(res, 409, "Index already exists.");
        if (!index.build() || !index.Save())
            return sendError(res, 400, "Index creation failed: " + index.error());
        sendOk(res, "Index on " + columnName + " created.");
    }));

    svr.Post(indexPath + "/rebuild", guarded([](const httplib::Request& req, httplib::Response& res) {
        string name = DataFrame().lookup(req.matches[1].str());
        if (name.empty())
            return sendError(res, 404, "Table not found: " + req.matches[1].str());

        Table table(name);
        string columnName;
        if (!findIndexColumn(table, req.matches[2].str(), res, columnName))
            return;

        Index index(&table, columnName);
        if (!index.check())
            return sendError(res, 404, "No index on " + columnName + ". Create it first.");
        if (!index.build() || !index.Save())
            return sendError(res, 400, "Index rebuild failed: " + index.error());
        sendOk(res, "Index on " + columnName + " rebuilt.");
    }));

    svr.Delete(indexPath, guarded([](const httplib::Request& req, httplib::Response& res) {
        string name = DataFrame().lookup(req.matches[1].str());
        if (name.empty())
            return sendError(res, 404, "Table not found: " + req.matches[1].str());

        Table table(name);
        string columnName;
        if (!findIndexColumn(table, req.matches[2].str(), res, columnName))
            return;

        Index index(&table, columnName);
        if (!index.check())
            return sendError(res, 404, "No index on " + columnName + ".");
        if (!index.Drop())
            return sendError(res, 500, index.error());
        sendOk(res, "Index on " + columnName + " dropped.");
    }));
}

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port < 1 || port > 65535) {
            cerr << "Invalid port: " << argv[1] << "\n";
            return 1;
        }
    }

    httplib::Server svr;
    registerRoutes(svr);

    if (!svr.set_mount_point("/", "./web"))
        cout << "No ./web folder found: only the /api routes are available.\n";

    cout << "MiniDB server running on http://localhost:" << port << "\n";
    cout << "Press Ctrl+C to stop.\n";

    if (!svr.listen("127.0.0.1", port)) {
        cerr << "Could not start the server on port " << port << ".\n";
        return 1;
    }
    return 0;
}
