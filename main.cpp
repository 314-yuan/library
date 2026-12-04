// 该指令仅对 MSVC 有效：把窄字符串字面量编码指定为 UTF-8。
#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include <iostream>
#include <string>
#include <cstdlib>  // system()
#include "User.h"
#include "Library.h"
#include "FileUtil.h"

using namespace std;

namespace {
bool isValidInputField(const string& value) {
    return !trim(value).empty() && value.find_first_of(",\r\n") == string::npos;
}

bool parsePositiveInt(const string& text, int& value) {
    string s = trim(text);
    if (s.empty()) return false;
    try {
        size_t used = 0;
        value = stoi(s, &used);
        return used == s.size() && value > 0;
    } catch (...) {
        return false;
    }
}
}

// 数据目录（所有 CSV 文件都放在该目录下，由 Library 统一管理）
const string DATA_DIR = "data";

// ==================== 登录主菜单 ====================
int showLoginMenu() {
    cout << "\n========== 图书馆借阅管理系统 ==========\n";
    cout << "  1. 管理员登录\n";
    cout << "  2. 学生/教师登录\n";
    cout << "  3. 学生注册\n";
    cout << "  0. 退出系统\n";
    cout << "========================================\n";
    return readInt("请选择操作: ");
}

// 学生注册
void registerStudent(UserManager& um) {
    cout << "\n---------- 学生注册 ----------\n";
    string u = readLine("用户名(学号): ");
    if (um.usernameExists(u)) {
        cout << "注册失败：该用户名已存在。\n";
        return;
    }
    string p = readLine("密码: ");
    string name = readLine("姓名: ");
    string department = readLine("院系: ");
    if (!isValidInputField(u) || !isValidInputField(p) ||
        !isValidInputField(name) || !isValidInputField(department)) {
        cout << "注册失败：必填字段不能为空或包含逗号。\n";
        return;
    }
    if (um.addStudent(Student(u, p, name, department, 5))) {
        cout << "注册成功！\n";
    } else {
        cout << "注册失败：账号已存在或信息不合法。\n";
    }
}

// ==================== 管理员：图书管理子菜单 ====================
void adminBookMenu(BookManager& bm, BorrowManager& brm) {
    while (true) {
        cout << "\n---------- 图书管理 ----------\n";
        cout << "  1. 新增资源   2. 删除资源   3. 修改资源\n";
        cout << "  4. 查询资源   5. 列出全部   0. 返回\n";
        int c = readInt("请选择: ");
        if (c == 1) {
            bm.addBook();
        } else if (c == 2) {
            bm.deleteBook(readInt("请输入要删除的资源编号: "), brm);
        } else if (c == 3) {
            bm.updateBook(readInt("请输入要修改的资源编号: "));
        } else if (c == 4) {
            bm.searchBooks(readLine("请输入搜索关键字: "));
        } else if (c == 5) {
            bm.listBooks();
        } else if (c == 0) {
            break;
        } else {
            cout << "无效选择，请重新输入。\n";
        }
    }
}

void adminReaderMenu(UserManager& um, BorrowManager& brm) {
    while (true) {
        cout << "\n---------- 借阅人管理 ----------\n";
        cout << "  1. 列出学生   2. 新增学生\n";
        cout << "  3. 修改学生   4. 删除学生\n";
        cout << "  5. 列出教师   6. 新增教师\n";
        cout << "  7. 修改教师   8. 删除教师   0. 返回\n";
        int c = readInt("请选择: ");
        if (c == 1) {
            um.listStudents();
        } else if (c == 2) {
            string username = readLine("用户名(学号): ");
            string password = readLine("密码: ");
            string name = readLine("姓名: ");
            string department = readLine("院系: ");
            if (!isValidInputField(username) || !isValidInputField(password) ||
                !isValidInputField(name) || !isValidInputField(department)) {
                cout << "新增失败：必填字段不能为空或包含逗号。\n";
            } else if (um.usernameExists(username)) {
                cout << "新增失败：该用户名已存在。\n";
            } else if (um.addStudent(Student(username, password, name, department, 5))) {
                cout << "新增学生成功。\n";
            } else {
                cout << "新增失败：学生信息不合法。\n";
            }
        } else if (c == 3) {
            string username = readLine("请输入要修改的学生学号: ");
            Student* student = um.findStudent(username);
            if (!student) {
                cout << "修改失败：未找到该学生。\n";
                continue;
            }
            string name = readLine("姓名(" + student->getName() + "): ");
            string department = readLine("院系(" + student->getDepartment() + "): ");
            string limitText = readLine("可借上限(" + to_string(student->getBorrowLimit()) + "): ");
            if (name.empty()) name = student->getName();
            if (department.empty()) department = student->getDepartment();
            int limit = student->getBorrowLimit();
            if (!limitText.empty() && !parsePositiveInt(limitText, limit)) limit = -1;
            if (um.updateStudent(username, name, department, limit)) {
                cout << "修改学生成功。\n";
            } else {
                cout << "修改失败：请检查院系、可借上限及当前借阅数量。\n";
            }
        } else if (c == 4) {
            string username = readLine("请输入要删除的读者用户名: ");
            if (brm.unreturnedCountForUser(username) > 0) {
                cout << "删除失败：该学生仍有未归还资源。\n";
            } else if (um.deleteStudent(username, brm)) {
                cout << "删除学生成功。\n";
            } else {
                cout << "删除失败：未找到该学生。\n";
            }
        } else if (c == 5) {
            um.listTeachers();
        } else if (c == 6) {
            string username = readLine("工号: ");
            string password = readLine("密码: ");
            string name = readLine("姓名: ");
            string department = readLine("院系: ");
            if (!isValidInputField(username) || !isValidInputField(password) ||
                !isValidInputField(name) || !isValidInputField(department)) {
                cout << "新增失败：必填字段不能为空或包含逗号。\n";
            } else if (um.usernameExists(username)) {
                cout << "新增失败：该账号已存在。\n";
            } else if (um.addTeacher(Teacher(username, password, name, department, 10))) {
                cout << "新增教师成功。\n";
            } else {
                cout << "新增失败：教师信息不合法。\n";
            }
        } else if (c == 7) {
            string username = readLine("请输入要修改的教师工号: ");
            Teacher* teacher = um.findTeacher(username);
            if (!teacher) {
                cout << "修改失败：未找到该教师。\n";
                continue;
            }
            string name = readLine("姓名(" + teacher->getName() + "): ");
            string department = readLine("院系(" + teacher->getDepartment() + "): ");
            string limitText = readLine("可借上限(" + to_string(teacher->getBorrowLimit()) + "): ");
            if (name.empty()) name = teacher->getName();
            if (department.empty()) department = teacher->getDepartment();
            int limit = teacher->getBorrowLimit();
            if (!limitText.empty() && !parsePositiveInt(limitText, limit)) limit = -1;
            if (um.updateTeacher(username, name, department, limit)) {
                cout << "修改教师成功。\n";
            } else {
                cout << "修改失败：请检查院系、可借上限及当前借阅数量。\n";
            }
        } else if (c == 8) {
            string username = readLine("请输入要删除的教师工号: ");
            if (brm.unreturnedCountForUser(username) > 0) {
                cout << "删除失败：该教师仍有未归还资源。\n";
            } else if (um.deleteTeacher(username, brm)) {
                cout << "删除教师成功。\n";
            } else {
                cout << "删除失败：未找到该教师。\n";
            }
        } else if (c == 0) {
            break;
        } else {
            cout << "无效选择，请重新输入。\n";
        }
    }
}

// ==================== 登录后的功能循环（多态：基类指针调用 showMenu）====================
// 参数改为 Library&：组合类作为统一入口，main 只需持有这一个对象。
void runUserLoop(User* user, Library& lib) {
    // 从 Library 取出三个成员对象的引用，供本函数使用
    UserManager& um = lib.getUsers();
    BookManager& bm = lib.getBooks();
    BorrowManager& brm = lib.getRecords();

    if (dynamic_cast<Admin*>(user) != nullptr) {
        // ===== 管理员功能 =====
        while (true) {
            user->showMenu(); // 多态：显示管理员菜单
            int c = readInt("请选择: ");
            if (c == 1) {
                adminBookMenu(bm, brm); // 图书资源管理（支持三种资源类型）
            } else if (c == 2) {
                adminReaderMenu(um, brm);
            } else if (c == 3) {
                brm.listAllRecords(); // 借阅记录查询
            } else if (c == 4) {
                brm.listOverdue();    // 逾期管理：列出逾期记录与罚款
            } else if (c == 0) {
                break;
            } else {
                cout << "无效选择，请重新输入。\n";
            }
        }
    } else if (dynamic_cast<Reader*>(user) != nullptr) {
        // ===== 学生/教师借阅功能：两者共享 Reader 的借阅接口 =====
        Reader* reader = dynamic_cast<Reader*>(user);
        while (true) {
            user->showMenu(); // 多态：显示读者菜单
            int c = readInt("请选择: ");
            if (c == 1) {
                bm.searchBooks(readLine("请输入搜索关键字: ")); // 查询图书
            } else if (c == 2) {
                // 借书：先列出全部资源，方便查看编号
                bm.listBooks();
                int id = readInt("请输入要借的资源编号: ");
                BookResource* res = bm.findBook(id);
                if (!res) {
                    cout << "未找到编号为 " << id << " 的资源。\n";
                } else {
                    brm.borrow(reader, res); // 实验六：关闭时统一保存，这里不再立即写文件
                }
            } else if (c == 3) {
                // 还书
                int id = readInt("请输入要归还的资源编号: ");
                BookResource* res = bm.findBook(id);
                // 实验六：归还由 returnBook 内部处理，关闭时统一保存
                brm.returnBook(reader, id, res);
            } else if (c == 4) {
                // 续借
                brm.renew(reader, readInt("请输入要续借的资源编号: "));
            } else if (c == 5) {
                brm.listUserRecords(reader->getUsername()); // 我的借阅记录
            } else if (c == 0) {
                break;
            } else {
                cout << "无效选择，请重新输入。\n";
            }
        }
    }
    cout << "已退出登录。\n";
}

// ==================== 主函数 ====================
int main() {
    system("chcp 65001 >nul"); // 控制台设为 UTF-8，避免中文乱码

    // 实验四：用 Library 组合类替代原先分散的三个管理器对象。
    // Library 内部组合了 UserManager / BookManager / BorrowManager，
    // 统一负责数据目录、默认数据生成、加载与保存。
    Library lib(DATA_DIR);
    lib.initDefaultData(); // 首次运行生成默认数据文件（内部会先确保目录存在）
    lib.load();            // 从 CSV 加载用户 / 图书资源 / 借阅记录

    UserManager& um = lib.getUsers(); // 登录与注册需要用到用户管理器

    // 登录循环：只有选择“0. 退出系统”才会结束
    while (true) {
        int choice = showLoginMenu();

        if (choice == 1) {
            // ---------- 管理员登录 ----------
            string u = readLine("用户名: ");
            string p = readLine("密码: ");
            User* user = um.login(u, p);
            if (user != nullptr && user->getRole() == "管理员") {
                cout << "欢迎您，" << user->getName() << "（管理员）！\n";
                runUserLoop(user, lib);
            } else {
                cout << "登录失败：用户名或密码错误，或非管理员账号。\n";
            }
        } else if (choice == 2) {
            // ---------- 读者登录 ----------
            string u = readLine("用户名(学号/工号): ");
            string p = readLine("密码: ");
            User* user = um.login(u, p);
            if (user != nullptr &&
                (user->getRole() == "学生" || user->getRole() == "教师")) {
                cout << "欢迎您，" << user->getName() << "（"
                     << user->getRole() << "）！\n";
                runUserLoop(user, lib);
            } else {
                cout << "登录失败：用户名或密码错误，或非读者账号。\n";
            }
        } else if (choice == 3) {
            registerStudent(um);
        } else if (choice == 0) {
            cout << "感谢使用，再见！\n";
            break;
        } else {
            cout << "无效选择，请重新输入。\n";
        }
    }

    // 实验六：关闭时保存。程序退出前一次性把内存中的用户/图书/借阅记录
    // 全部写回 CSV 文件；下次启动时由 lib.load() 加载。
    lib.save();
    cout << "数据已保存。\n";

    return 0;
}
