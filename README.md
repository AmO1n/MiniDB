# MiniDB

A small file-based database written in C++, with a terminal interface and a web interface.

Each table is stored as plain text files: `name.schema` describes the columns,
`name.db` holds the rows, and `name_column.idx` holds an index.

## Features

- Column types: `int`, `float`, `string`
- `PRIMARY KEY` and `NOT NULL` constraints
- `INSERT`, `SELECT`, `UPDATE`, `DELETE`, `ALTER`
- `WHERE` with `=`, `!=`, `<`, `>`, `<=`, `>=`, `IS NULL`, `IS NOT NULL`, `AND`, `OR`
- `ORDER BY ... ASC/DESC` and `LIMIT`
- Indexes that speed up `=`, `<`, `>`, `<=`, `>=` lookups and stay up to date automatically
- A web interface to browse tables, add and delete rows, run queries and manage indexes

## Building

You need Visual Studio 2022 or later with the "Desktop development with C++" workload.

There are two programs. They share `Table.cpp`, `Index.cpp` and `Data.cpp`, but each has its own `main()`, so they are built separately.

### Terminal version (`MiniDB.exe`)

Open `MiniDB.slnx` in Visual Studio and build it (F5 to build and run).

### Web server (`minidb_server.exe`)

1. Open **Developer PowerShell for VS** from the Start menu. A normal terminal doesn't know where the compiler is.
2. Go to the project folder:
   ```
   cd path\to\MiniDB
   ```
3. Build:
   ```
   cl /nologo /EHsc /std:c++17 /O2 /bigobj /Fe:minidb_server.exe server.cpp Table.cpp Index.cpp Data.cpp
   ```

This creates `minidb_server.exe` in the project folder. `/bigobj` is needed because `httplib.h` is large. You can delete the `.obj` files it leaves behind.

Rebuild after any change to the C++ code. Stop the server first, or the compiler can't overwrite the `.exe`.

## Running the web version

Start the server from the project folder (where the `web` folder is):

```
.\minidb_server.exe
```

Then open http://localhost:8080 in your browser. Stop the server with Ctrl+C.

The server only accepts connections from your own computer and has no login, so don't expose it to a network.

## Command examples

```
INSERT 1,jhon,17.8
SELECT *
SELECT name, grade WHERE grade >= 15 ORDER BY grade DESC LIMIT 5
UPDATE grade SET 15 WHERE id = 9
DELETE WHERE id = 8
ALTER ADD age int DEFAULT 20
ALTER DROP age
CREATE INDEX grade
DROP TABLE students
```

In the terminal version, type `FROM tablename` on the line after the command.

## Limitations

- Values can't contain spaces or commas.
- One user at a time. There is no login.
- Saving is not crash-safe yet: a crash during a save can lose a table.

## Credits

- [cpp-httplib](https://github.com/yhirose/cpp-httplib) by Yuji Hirose (MIT license)
- [nlohmann/json](https://github.com/nlohmann/json) by Niels Lohmann (MIT license)

## License

MIT. See [LICENSE](LICENSE).