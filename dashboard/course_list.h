
#ifndef COURSE_LIST_H
#define COURSE_LIST_H

#include "../database/database.h"

#include <string>
#include <vector>

struct CourseInfo {
    std::string maLHP;
    std::string tenHP;
    int soTinChi = 0;
    std::string hoTenGV;
    int siSoHienTai = 0;
    int siSoToiDa = 0;
    std::string trangThai;
    bool daDangKy = false;
};

class CourseList {
private:
    Database& db;

public:
    explicit CourseList(Database& database);

    bool getOpenClasses(std::vector<CourseInfo>& courses);

    bool getOpenClasses(
        std::vector<CourseInfo>& courses,
        const std::string& maSV
    );

    void displayOpenClasses();
};

#endif
