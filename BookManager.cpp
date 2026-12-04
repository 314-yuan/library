// 该指令仅对 MSVC 有效：把窄字符串字面量编码指定为 UTF-8。
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include "BookManager.h"
#include "FileUtil.h"
#include "BorrowManager.h"
#include "TemplateUtil.h" // 实验五：通用模板函数 findPtr / forEach
#include <iostream>
#include <iomanip>
#include <fstream>        // 实验六：ifstream / ofstream 文件流

using namespace std;

namespace {
bool parseStrictInt(const string& text, int& value) {
    string s = trim(text);
    if (s.empty()) return false;
    try {
        size_t used = 0;
        value = stoi(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

bool isValidISBN(const string& isbn) {
    string compact;
    for (char ch : isbn) {
        if (ch == '-' || ch == ' ') continue;
        compact += ch;
    }

    if (compact.size() == 10) {
        int sum = 0;
        for (size_t i = 0; i < 10; ++i) {
            int digit;
            if (i == 9 && (compact[i] == 'X' || compact[i] == 'x')) {
                digit = 10;
            } else if (compact[i] >= '0' && compact[i] <= '9') {
                digit = compact[i] - '0';
            } else {
                return false;
            }
            sum += static_cast<int>(10 - i) * digit;
        }
        return sum % 11 == 0;
    }

    if (compact.size() == 13) {
        int sum = 0;
        for (size_t i = 0; i < 13; ++i) {
            if (compact[i] < '0' || compact[i] > '9') return false;
            int digit = compact[i] - '0';
            sum += digit * (i % 2 == 0 ? 1 : 3);
        }
        return sum % 10 == 0;
    }
    return false;
}

bool isValidTextField(const string& value) {
    return !trim(value).empty() && value.find_first_of(",\r\n") == string::npos;
}
}

BookManager::BookManager(const string& filePath) : path(filePath) {}

BookManager::~BookManager() {
    // 逐个释放 new 出来的资源对象；虚析构保证派生类被正确销毁
    for (auto b : books) {
        delete b;
    }
}

// 实验六：对象级加载。打开输入文件流，逐行调用 readFrom 工厂创建派生类对象，
// 直到读到文件尾（readFrom 返回 nullptr）。
void BookManager::load() {
    ifstream in(path);
    BookResource* r = nullptr;
    while ((r = BookResource::readFrom(in)) != nullptr) {
        books.push_back(r);
    }
}

// 实验六：对象级存盘。打开输出文件流，用重载的 << 把每个对象写入流；
// 内部调用虚函数 writeTo，不同类型写出不同字段（多态）。
void BookManager::save() const {
    ofstream out(path);
    if (!out) {
        cerr << "错误：无法写入文件 " << path << endl;
        return;
    }
    for (const auto& b : books) {
        out << *b;
    }
}

void BookManager::reconcileAvailability(const BorrowManager& records) {
    for (auto book : books) {
        if (dynamic_cast<EResource*>(book) != nullptr) continue;
        int available = book->getTotal() - records.unreturnedCountForBook(book->getId());
        book->setAvailable(available > 0 ? available : 0);
    }
}

// 列出全部资源：表头带“类型”列，showInfo 是多态调用，不同类型显示不同字段
void BookManager::listBooks() const {
    cout << "\n---------------- 图书资源列表 ----------------\n";
    cout << left
         << setw(6)  << "编号"
         << setw(10) << "类型"
         << setw(20) << "题名"
         << setw(14) << "作者/期号/格式"
         << setw(12) << "分类/ISSN/来源"
         << setw(8)  << "可借/总\n";
    // forEach 模板遍历：对每个资源指针调用 showInfo（虚函数，多态显示）
    forEach(books, [](BookResource* b) { b->showInfo(); });
    cout << "共 " << books.size() << " 条资源。\n"; // size()：容器元素个数
    cout << "----------------------------------------------\n";
}

// 按关键字搜索：在编号/题名/出版社/类型名里做“包含”匹配
void BookManager::searchBooks(const string& keyword) const {
    cout << "\n---------------- 搜索结果 ----------------\n";
    bool found = false;
    for (const auto& b : books) {
        if (to_string(b->getId()).find(keyword) != string::npos ||
            b->getTitle().find(keyword) != string::npos ||
            b->getPublisher().find(keyword) != string::npos ||
            b->getType().find(keyword) != string::npos) { // getType 也是虚函数
            b->showInfo();
            found = true;
        }
    }
    if (!found) cout << "没有找到匹配的资源。\n";
    cout << "------------------------------------------\n";
}

// 按编号查找，返回基类指针；找不到返回 nullptr。
// 用模板函数 findPtr 替换手写循环：lambda 作为谓词判断编号是否匹配。
BookResource* BookManager::findBook(int id) {
    return findPtr(books, [id](BookResource* b) { return b->getId() == id; });
}

// 下一个可用编号 = 当前最大编号 + 1（初始从 1001 开始）
int BookManager::getNextId() const {
    int maxId = 1000;
    for (const auto& b : books) {
        if (b->getId() > maxId) maxId = b->getId();
    }
    return maxId + 1;
}

// 交互式新增：先选资源类型，再输入该类型的专属字段
void BookManager::addBook() {
    cout << "\n---------- 新增图书资源 ----------\n";
    cout << "  1. 一般图书   2. 杂志   3. 电子资源\n";
    int type = readInt("请选择资源类型: ");
    if (type < 1 || type > 3) {
        cout << "无效的类型选择。\n";
        return;
    }

    int id = getNextId();
    string title = readLine("题名: ");
    string publisher = readLine("出版社/来源: ");
    if (!isValidTextField(title) || !isValidTextField(publisher)) {
        cout << "新增失败：题名和出版社/来源不能为空，且不能包含逗号。\n";
        return;
    }

    BookResource* r = nullptr;
    if (type == 1) {
        int total = readInt("总数量: "); // 纸质资源才需要副本数量
        if (total <= 0) {
            cout << "新增失败：总数量必须大于 0。\n";
            return;
        }
        string author = readLine("作者: ");
        string isbn = readLine("ISBN: ");
        string category = readLine("分类: ");
        if (!isValidTextField(author) || !isValidTextField(category) || !isValidISBN(isbn)) {
            cout << "新增失败：作者、分类不能为空且不能包含逗号，ISBN 校验未通过。\n";
            return;
        }
        r = new GeneralBook(id, title, publisher, total, total, author, isbn, category);
    } else if (type == 2) {
        int total = readInt("总数量: ");
        if (total <= 0) {
            cout << "新增失败：总数量必须大于 0。\n";
            return;
        }
        string issue = readLine("期号: ");
        string issn = readLine("ISSN: ");
        if (!isValidTextField(issue) || !isValidTextField(issn)) {
            cout << "新增失败：期号和 ISSN 不能为空，且不能包含逗号。\n";
            return;
        }
        r = new Magazine(id, title, publisher, total, total, issue, issn);
    } else {
        // 电子资源无副本数量，不询问总数量，直接询问专属字段
        string format = readLine("文件格式(PDF/EPUB等): ");
        string url = readLine("下载地址/数据库: ");
        if (!isValidTextField(format) || !isValidTextField(url)) {
            cout << "新增失败：文件格式和下载地址/数据库不能为空，且不能包含逗号。\n";
            return;
        }
        r = new EResource(id, title, publisher, format, url);
    }
    // 新增时纸质资源都可借，故可借数量 = 总数量（电子资源无此概念）
    // 注意：实验六改为“关闭时保存”，这里只改内存，不再立即写文件。
    books.push_back(r);
    cout << "新增成功，资源编号为 " << id << "。\n";
}

// 直接添加（默认数据初始化用），接管传入指针的所有权
void BookManager::addBook(BookResource* b) {
    books.push_back(b);
}

// 删除指定编号的资源
void BookManager::deleteBook(int id, const BorrowManager& records) {
    for (auto it = books.begin(); it != books.end(); ++it) {
        if ((*it)->getId() == id) {
            if (records.unreturnedCountForBook(id) > 0) {
                cout << "删除失败：该资源仍有未归还记录。\n";
                return;
            }
            delete *it;       // 先释放堆上的对象
            books.erase(it);  // 再从容器移除
            cout << "删除成功。\n";
            return;
        }
    }
    cout << "未找到编号为 " << id << " 的资源。\n";
}

// 修改：公共字段 + 按类型修改专属字段（用 dynamic_cast 判断实际类型）
void BookManager::updateBook(int id) {
    BookResource* b = findBook(id);
    if (!b) {
        cout << "未找到编号为 " << id << " 的资源。\n";
        return;
    }

    cout << "\n---------- 修改资源（直接回车表示不修改）----------\n";
    string t = readLine("新题名(" + b->getTitle() + "): ");
    string p = readLine("新出版社/来源(" + b->getPublisher() + "): ");
    if (t.empty()) t = b->getTitle();
    if (p.empty()) p = b->getPublisher();

    int newTotal = b->getTotal();
    int outstanding = b->getTotal() - b->getAvailable();
    if (dynamic_cast<EResource*>(b) == nullptr) {
        string totalStr = readLine("新总数量(" + to_string(b->getTotal()) + "): ");
        if (!totalStr.empty() && !parseStrictInt(totalStr, newTotal)) {
            cout << "修改失败：总数量必须是整数。\n";
            return;
        }
        if (newTotal <= 0 || newTotal < outstanding) {
            cout << "修改失败：总数量必须大于 0，且不能小于当前已借数量("
                 << outstanding << ")。\n";
            return;
        }
    }

    string author, isbn, category, issue, issn, format, url;
    GeneralBook* general = dynamic_cast<GeneralBook*>(b);
    Magazine* magazine = dynamic_cast<Magazine*>(b);
    EResource* electronic = dynamic_cast<EResource*>(b);
    if (general) {
        author = readLine("新作者(" + general->getAuthor() + "): ");
        isbn = readLine("新ISBN(" + general->getIsbn() + "): ");
        category = readLine("新分类(" + general->getCategory() + "): ");
        if (author.empty()) author = general->getAuthor();
        bool isbnChanged = !isbn.empty();
        if (!isbnChanged) isbn = general->getIsbn();
        if (category.empty()) category = general->getCategory();
        if (isbnChanged && !isValidISBN(isbn)) {
            cout << "修改失败：ISBN 校验未通过。\n";
            return;
        }
    } else if (magazine) {
        issue = readLine("新期号(" + magazine->getIssue() + "): ");
        issn = readLine("新ISSN(" + magazine->getIssn() + "): ");
        if (issue.empty()) issue = magazine->getIssue();
        if (issn.empty()) issn = magazine->getIssn();
    } else if (electronic) {
        format = readLine("新格式(" + electronic->getFormat() + "): ");
        url = readLine("新下载地址(" + electronic->getUrl() + "): ");
        if (format.empty()) format = electronic->getFormat();
        if (url.empty()) url = electronic->getUrl();
    }

    if (!isValidTextField(t) || !isValidTextField(p) ||
        (general && (!isValidTextField(author) || !isValidTextField(category))) ||
        (magazine && (!isValidTextField(issue) || !isValidTextField(issn))) ||
        (electronic && (!isValidTextField(format) || !isValidTextField(url)))) {
        cout << "修改失败：文本字段不能为空，且不能包含逗号。\n";
        return;
    }

    b->setTitle(t);
    b->setPublisher(p);
    if (!electronic) {
        b->setTotal(newTotal);
        b->setAvailable(newTotal - outstanding);
    }
    if (general) {
        general->setAuthor(author);
        general->setIsbn(isbn);
        general->setCategory(category);
    } else if (magazine) {
        magazine->setIssue(issue);
        magazine->setIssn(issn);
    } else if (electronic) {
        electronic->setFormat(format);
        electronic->setUrl(url);
    }
    cout << "修改成功。\n";
}
