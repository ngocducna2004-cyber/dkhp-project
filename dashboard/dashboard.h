
#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <string>
#include "../database/database.h"
#include "../auth/login.h"

struct DashboardData {
    std::string tenDangNhap;
    std::string maSV;
    std::string tenDotDangKy;
    std::string tenHocKy;
    
    int tongTinChi = 0;
    int soLopDaDangKy = 0;
    int soLopCho = 0;
    int gioiHanTinChi = 0;
};

class Dashboard {
private:
    Database& db;

public:
    explicit Dashboard(Database& database);

    bool getStudentData(
        const User& user,
        DashboardData& data
    );

    void displayStudentDashboard(
        const User& user
    );
};

#endif
