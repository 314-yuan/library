#include "../BookManager.h"
#include "../FileUtil.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <sstream>

int main() {
    const std::string path = "tests/book_list_display_test_books.csv";
    writeCSV(path, {
        {"book", "1001", "C++ Primer", "人民邮电出版社", "10", "9",
         "Stanley B. Lippman", "9787115333615", "编程"},
        {"magazine", "2001", "程序员", "CSDN", "20", "20",
         "2026-10", "1672-5945"},
        {"eresource", "3001", "C++标准库(电子版)", "电子工业出版社", "0", "0",
         "PDF", "http://lib.example.com/3001"}
    });

    BookManager manager(path);
    manager.load();

    std::ostringstream captured;
    std::streambuf* oldBuffer = std::cout.rdbuf(captured.rdbuf());
    manager.listBooks();
    std::cout.rdbuf(oldBuffer);

    const std::string output = captured.str();
    assert(output.find("图书资源列表") != std::string::npos);
    assert(output.find("共 3 条资源") != std::string::npos);
    assert(output.find("编号") != std::string::npos);
    assert(output.find("书名") != std::string::npos);
    assert(output.find("作者/期号/格式") != std::string::npos);
    assert(output.find("分类/ISSN/来源") != std::string::npos);
    assert(output.find("C++ Primer") != std::string::npos);
    assert(output.find("程序员") != std::string::npos);
    assert(output.find("C++标准库(电子版)") != std::string::npos);
    assert(output.find("+----------+") != std::string::npos);

    std::remove(path.c_str());
}
