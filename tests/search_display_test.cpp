#include "../BookManager.h"
#include "../FileUtil.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <sstream>

int main() {
    const std::string path = "tests/search_display_test_books.csv";
    writeCSV(path, {
        {"book", "1002", "算法导论", "机械工业出版社", "8", "7",
         "Thomas H. Cormen", "9787111407010", "计算机"},
        {"book", "1003", "三体", "重庆出版社", "15", "15",
         "刘慈欣", "9787536692930", "科幻"}
    });

    BookManager manager(path);
    manager.load();

    std::ostringstream captured;
    std::streambuf* oldBuffer = std::cout.rdbuf(captured.rdbuf());
    manager.searchBooks("机械工业");
    std::cout.rdbuf(oldBuffer);

    const std::string output = captured.str();
    assert(output.find("搜索结果") != std::string::npos);
    assert(output.find("搜索关键词：机械工业") != std::string::npos);
    assert(output.find("共找到 1 条结果") != std::string::npos);
    assert(output.find("编号") != std::string::npos);
    assert(output.find("书名") != std::string::npos);
    assert(output.find("作者/期号/格式") != std::string::npos);
    assert(output.find("分类/ISSN/来源") != std::string::npos);
    assert(output.find("算法导论") != std::string::npos);
    assert(output.find("三体") == std::string::npos);

    std::remove(path.c_str());
}
