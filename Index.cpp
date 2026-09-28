#include "Table.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include"Index.h"



void Index::build() {
    int columnIndex = table->findColumn(columnName);

    if (columnIndex == -1) {
        cout << "invalid index column" << endl;
        return;
    }



    
}
