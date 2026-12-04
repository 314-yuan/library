#include "../BookResource.h"
#include "../FileUtil.h"

#include <cassert>
#include <cstdio>
#include <sstream>
#include <string>
#include <vector>

int main() {
    std::vector<std::string> fields;
    assert(parseCSVLine("book,1,\"A, title\",\"Press \"\"A\"\"\",2,2,Author,123456789X,Category", fields));
    assert(fields.size() == 9);
    assert(fields[2] == "A, title");
    assert(fields[3] == "Press \"A\"");

    const std::string path = "tests/csv_roundtrip_test_data.tmp";
    const std::vector<std::vector<std::string>> userRows = {
        { "reader", "S9001", "pw", "Name, Jr.", "Department", "男",
          "13800000000", "5", "0" }
    };
    writeCSV(path, userRows);
    std::vector<std::vector<std::string>> loadedRows = readCSV(path);
    assert(loadedRows == userRows);
    std::remove(path.c_str());

    std::stringstream rows;
    rows << "\nunknown,row\n"
         << "book,9001,\"Title, with comma\",\"Press \"\"A\"\"\",2,2,\"Author, Jr.\",123456789X,Category\n"
         << "   \n"
         << "magazine,9002,Issue,Publisher,3,3,2026-12,1234-5678\n";

    BookResource* first = BookResource::readFrom(rows);
    assert(first != nullptr);
    assert(first->getTitle() == "Title, with comma");
    assert(first->getPublisher() == "Press \"A\"");
    GeneralBook* general = dynamic_cast<GeneralBook*>(first);
    assert(general != nullptr);
    assert(general->getAuthor() == "Author, Jr.");

    BookResource* second = BookResource::readFrom(rows);
    assert(second != nullptr);
    assert(second->getId() == 9002);
    assert(BookResource::readFrom(rows) == nullptr);

    std::stringstream serialized;
    serialized << *first;
    BookResource* roundTripped = BookResource::readFrom(serialized);
    assert(roundTripped != nullptr);
    assert(roundTripped->getTitle() == first->getTitle());
    assert(roundTripped->getPublisher() == first->getPublisher());
    assert(dynamic_cast<GeneralBook*>(roundTripped)->getAuthor() == general->getAuthor());

    delete first;
    delete second;
    delete roundTripped;
}
