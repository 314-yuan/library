// 该指令仅对 MSVC 有效：把窄字符串字面量编码指定为 UTF-8。
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include "User.h"
#include "BorrowManager.h"
#include "FileUtil.h"
#include "TemplateUtil.h" // 实验五：通用模板函数 findPtr / forEach
#include <iostream>

using namespace std;

namespace {
bool isValidUserField(const string& value) {
    return !trim(value).empty() && value.find_first_of(",\r\n") == string::npos;
}

}

// ==================== 基类 User ====================

User::User(const string& u, const string& p, const string& n)
    : username(u), password(p), name(n) {}

// ==================== 派生类 Admin ====================

Admin::Admin(const string& u, const string& p, const string& n)
    : User(u, p, n) {}

string Admin::getRole() const { return "管理员"; }

void Admin::showMenu() {
    cout << "\n================ 管理员菜单 ================\n";
    cout << "  1. 图书管理\n";
    cout << "  2. 借阅人管理\n";
    cout << "  3. 借阅记录查询\n";
    cout << "  4. 逾期管理\n";
    cout << "  0. 退出登录\n";
    cout << "===========================================\n";
}

// 管理员序列化为 CSV。
vector<string> Admin::toCSV() const {
    return { "admin", username, password, name, "", "", "0", "0" };
}

// ==================== 中间类 Reader ====================

Reader::Reader(const string& u, const string& p, const string& n,
               const string& department, int limit)
    : User(u, p, n), department(department), borrowLimit(limit), borrowedCount(0) {}

// ==================== 派生类 Student ====================

Student::Student(const string& studentId, const string& password,
                 const string& name, const string& department, int limit)
    : Reader(studentId, password, name, department, limit) {}

string Student::getRole() const { return "学生"; }

void Student::showMenu() {
    cout << "\n================ 读者菜单 ================\n";
    cout << "  1. 查询图书\n";
    cout << "  2. 借书\n";
    cout << "  3. 还书\n";
    cout << "  4. 续借\n";
    cout << "  5. 我的借阅记录\n";
    cout << "  0. 退出登录\n";
    cout << "=========================================\n";
}

vector<string> Student::toCSV() const {
    return { "student", username, password, name, getDepartment(),
             to_string(getBorrowLimit()), to_string(getBorrowedCount()) };
}

Teacher::Teacher(const string& employeeId, const string& password,
                 const string& name, const string& department, int limit)
    : Reader(employeeId, password, name, department, limit) {}

string Teacher::getRole() const { return "教师"; }

void Teacher::showMenu() {
    cout << "\n================ 教师菜单 ================\n";
    cout << "  1. 查询资源\n";
    cout << "  2. 借阅资源\n";
    cout << "  3. 归还资源\n";
    cout << "  4. 续借资源\n";
    cout << "  5. 我的借阅记录\n";
    cout << "  0. 退出登录\n";
    cout << "=========================================\n";
}

vector<string> Teacher::toCSV() const {
    return { "teacher", username, password, name, getDepartment(),
             to_string(getBorrowLimit()), to_string(getBorrowedCount()) };
}

// ==================== UserManager ====================

UserManager::UserManager(const string& filePath) : path(filePath) {}

UserManager::~UserManager() {
    // 遍历基类指针容器逐个释放；虚析构保证派生类被正确销毁
    for (auto u : users) {
        delete u;
    }
}

// 从 CSV 加载所有用户
void UserManager::load() {
    for (const auto& row : readCSV(path)) {
        User* u = createUser(row); // 工厂式创建
        if (u) users.push_back(u);
    }
}

// 把所有用户写回 CSV（多态：不同角色生成不同行）
void UserManager::save() const {
    vector<vector<string>> rows;
    for (const auto& u : users) {
        rows.push_back(u->toCSV());
    }
    writeCSV(path, rows);
}

// 工厂式创建：根据第一列“角色”决定创建哪种用户对象。
User* UserManager::createUser(const vector<string>& f) {
    if (f.size() < 4) return nullptr;
    if (f[0] == "admin") {
        return new Admin(f[1], f[2], f[3]);
    } else if (f[0] == "reader" || f[0] == "student") {
        const bool legacyReader = f[0] == "reader";
        int limit = f.size() > (legacyReader ? 6 : 5)
            ? toInt(f[legacyReader ? 6 : 5], 5) : 5;
        int count = f.size() > (legacyReader ? 7 : 6)
            ? toInt(f[legacyReader ? 7 : 6], 0) : 0;
        const string department = legacyReader
            ? (f.size() > 8 ? f[8] : "")
            : (f.size() > 4 ? f[4] : "");
        Student* r = new Student(f[1], f[2], f[3], department, limit);
        r->setBorrowedCount(count); // 恢复已借数量
        return r;
    } else if (f[0] == "teacher") {
        int limit = f.size() > 5 ? toInt(f[5], 5) : 5;
        int count = f.size() > 6 ? toInt(f[6], 0) : 0;
        Teacher* teacher = new Teacher(f[1], f[2], f[3],
                                       f.size() > 4 ? f[4] : "", limit);
        teacher->setBorrowedCount(count);
        return teacher;
    }
    return nullptr;
}

void UserManager::addAdmin(const Admin& a) {
    users.push_back(new Admin(a));
}

bool UserManager::addStudent(const Student& student) {
    if (!isValidUserField(student.getUsername()) || student.checkPassword("") ||
        !isValidUserField(student.getName()) ||
        !isValidUserField(student.getDepartment()) ||
        student.getBorrowLimit() <= 0 ||
        usernameExists(student.getUsername())) {
        return false;
    }
    users.push_back(new Student(student));
    return true;
}

bool UserManager::addTeacher(const Teacher& teacher) {
    if (!isValidUserField(teacher.getUsername()) ||
        teacher.checkPassword("") ||
        !isValidUserField(teacher.getName()) ||
        !isValidUserField(teacher.getDepartment()) ||
        teacher.getBorrowLimit() <= 0 || usernameExists(teacher.getUsername())) {
        return false;
    }
    users.push_back(new Teacher(teacher));
    return true;
}

Student* UserManager::findStudent(const string& username) const {
    for (auto user : users) {
        Student* student = dynamic_cast<Student*>(user);
        if (student && student->getUsername() == username) return student;
    }
    return nullptr;
}

Teacher* UserManager::findTeacher(const string& username) const {
    for (auto user : users) {
        Teacher* teacher = dynamic_cast<Teacher*>(user);
        if (teacher && teacher->getUsername() == username) return teacher;
    }
    return nullptr;
}

bool UserManager::updateStudent(const string& username, const string& name,
                                const string& department, int borrowLimit) {
    Student* student = findStudent(username);
    if (!student || !isValidUserField(name) || !isValidUserField(department) ||
        borrowLimit <= 0 ||
        borrowLimit < student->getBorrowedCount()) {
        return false;
    }
    student->setName(name);
    student->setDepartment(department);
    student->setBorrowLimit(borrowLimit);
    return true;
}

bool UserManager::deleteStudent(const string& username, const BorrowManager& records) {
    if (records.unreturnedCountForUser(username) > 0) return false;
    for (auto it = users.begin(); it != users.end(); ++it) {
        Student* student = dynamic_cast<Student*>(*it);
        if (student && student->getUsername() == username) {
            delete *it;
            users.erase(it);
            return true;
        }
    }
    return false;
}

bool UserManager::updateTeacher(const string& username, const string& name,
                                const string& department, int borrowLimit) {
    Teacher* teacher = findTeacher(username);
    if (!teacher || !isValidUserField(name) || !isValidUserField(department) ||
        borrowLimit <= 0 ||
        borrowLimit < teacher->getBorrowedCount()) {
        return false;
    }
    teacher->setName(name);
    teacher->setDepartment(department);
    teacher->setBorrowLimit(borrowLimit);
    return true;
}

bool UserManager::deleteTeacher(const string& username, const BorrowManager& records) {
    if (records.unreturnedCountForUser(username) > 0) return false;
    for (auto it = users.begin(); it != users.end(); ++it) {
        Teacher* teacher = dynamic_cast<Teacher*>(*it);
        if (teacher && teacher->getUsername() == username) {
            delete *it;
            users.erase(it);
            return true;
        }
    }
    return false;
}

void UserManager::listStudents() const {
    cout << "\n---------------- 学生列表 ----------------\n";
    bool found = false;
    for (auto user : users) {
        Student* student = dynamic_cast<Student*>(user);
        if (student) {
            cout << student->getUsername() << "  " << student->getName()
                 << "  " << student->getDepartment()
                 << "  已借 " << student->getBorrowedCount() << "/"
                 << student->getBorrowLimit() << "\n";
            found = true;
        }
    }
    if (!found) cout << "暂无学生信息。\n";
    cout << "------------------------------------------\n";
}

void UserManager::listTeachers() const {
    cout << "\n---------------- 教师列表 ----------------\n";
    bool found = false;
    for (auto user : users) {
        Teacher* teacher = dynamic_cast<Teacher*>(user);
        if (teacher) {
            cout << teacher->getUsername() << "  " << teacher->getName()
                 << "  " << teacher->getDepartment()
                 << "  已借 " << teacher->getBorrowedCount() << "/"
                 << teacher->getBorrowLimit() << "\n";
            found = true;
        }
    }
    if (!found) cout << "暂无教师信息。\n";
    cout << "------------------------------------------\n";
}

void UserManager::reconcileBorrowedCounts(const BorrowManager& records) {
    for (auto user : users) {
        Reader* reader = dynamic_cast<Reader*>(user);
        if (reader) {
            reader->setBorrowedCount(records.unreturnedCountForUser(reader->getUsername()));
        }
    }
}

bool UserManager::usernameExists(const string& u) const {
    // findPtr 查找第一个用户名匹配的元素，找到则返回非空指针
    return findPtr(users, [&u](User* x) { return x->getUsername() == u; }) != nullptr;
}

User* UserManager::login(const string& u, const string& p) {
    // findPtr 查找用户名与密码都匹配的用户
    return findPtr(users, [&](User* x) {
        return x->getUsername() == u && x->checkPassword(p);
    });
}

void UserManager::listAllUsers() const {
    cout << "\n---------------- 用户列表 ----------------\n";
    // forEach 模板遍历；u->getRole() 是虚函数调用，多态返回不同角色名
    forEach(users, [](User* u) {
        cout << "[" << u->getRole() << "] " << u->getUsername()
             << "  " << u->getName() << "\n";
    });
    cout << "------------------------------------------\n";
}
