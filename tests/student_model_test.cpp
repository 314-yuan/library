#include "../User.h"
#include "../BorrowManager.h"

#include <cassert>
#include <string>
#include <vector>

int main() {
    User* legacy = UserManager::createUser({
        "reader", "S9001", "pw", "张三", "男", "13800000000",
        "5", "0", "计算机科学与技术学院"
    });
    assert(legacy != nullptr);
    assert(dynamic_cast<Student*>(legacy) != nullptr);
    assert(legacy->getRole() == "学生");
    assert(legacy->toCSV() == std::vector<std::string>({
        "student", "S9001", "pw", "张三", "计算机科学与技术学院", "5", "0"
    }));

    User* student = UserManager::createUser({
        "student", "S9002", "pw", "李四", "软件工程", "5", "0"
    });
    assert(student != nullptr);
    assert(dynamic_cast<Student*>(student) != nullptr);
    assert(student->getRole() == "学生");
    assert(student->toCSV() == std::vector<std::string>({
        "student", "S9002", "pw", "李四", "软件工程", "5", "0"
    }));

    UserManager manager("unused-users.csv");
    BorrowManager records("unused-records.csv");
    assert(manager.addStudent(Student("S1001", "pw", "学生甲", "计算机学院", 5)));
    assert(manager.addTeacher(Teacher("T1001", "pw", "教师甲", "计算机学院", 10)));
    assert(manager.findStudent("S1001") != nullptr);
    assert(manager.findStudent("T1001") == nullptr);
    assert(manager.findTeacher("T1001") != nullptr);
    assert(manager.findTeacher("S1001") == nullptr);
    assert(manager.updateStudent("S1001", "学生乙", "软件学院", 6));
    assert(manager.findStudent("S1001")->getName() == "学生乙");
    assert(manager.deleteStudent("S1001", records));
    assert(manager.findStudent("S1001") == nullptr);
    assert(manager.findTeacher("T1001") != nullptr);

    UserManager projectUsers("data/users.csv");
    projectUsers.load();
    assert(dynamic_cast<Admin*>(projectUsers.login("admin", "123456")) != nullptr);
    assert(dynamic_cast<Student*>(projectUsers.login("2023001", "123456")) != nullptr);
    assert(dynamic_cast<Student*>(projectUsers.login("2023002", "123456")) != nullptr);
    assert(dynamic_cast<Teacher*>(projectUsers.login("T1001", "123456")) != nullptr);

    delete legacy;
    delete student;
}
