#include "../BorrowManager.h"
#include "../FileUtil.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <sstream>

int main() {
    const std::string path = "tests/borrow_display_test_records.csv";
    writeCSV(path, {
        {"2023001", "1001", "C++ Primer", "一般图书",
         "2026-10-21", "2026-11-20", "2026-10-21"},
        {"2023001", "1002", "算法导论", "一般图书",
         "2026-10-22", "2026-11-21", ""}
    });

    BorrowManager manager(path);
    manager.load();

    std::ostringstream captured;
    std::streambuf* oldBuffer = std::cout.rdbuf(captured.rdbuf());
    manager.listUserRecords("2023001");
    std::cout.rdbuf(oldBuffer);

    const std::string output = captured.str();
    assert(output.find("我的借阅记录") != std::string::npos);
    assert(output.find("用户名") != std::string::npos);
    assert(output.find("归还日期") != std::string::npos);
    assert(output.find("C++ Primer") != std::string::npos);
    assert(output.find("算法导论") != std::string::npos);
    assert(output.find("未还") != std::string::npos);
    assert(output.find("+----------+") != std::string::npos);

    captured.str("");
    captured.clear();
    oldBuffer = std::cout.rdbuf(captured.rdbuf());
    manager.listAllRecords();
    std::cout.rdbuf(oldBuffer);
    assert(captured.str().find("全部借阅记录") != std::string::npos);
    assert(captured.str().find("应还日期") != std::string::npos);
    assert(captured.str().find("未还") != std::string::npos);

    captured.str("");
    captured.clear();
    oldBuffer = std::cout.rdbuf(captured.rdbuf());
    manager.listOverdue();
    std::cout.rdbuf(oldBuffer);
    assert(captured.str().find("逾期记录") != std::string::npos);
    assert(captured.str().find("逾期天数") != std::string::npos);
    assert(captured.str().find("罚款") != std::string::npos);

    std::remove(path.c_str());
}
