
#include "dashboard.h"

#include <iostream>
#include <string>
#include <sql.h>
#include <sqlext.h>

using namespace std;

Dashboard::Dashboard(Database& database)
    : db(database) {
}

// Ham hien thi loi SQL
static void showDashboardError(
    SQLHSTMT stmt,
    const string& action
) {
    SQLCHAR state[6] = {};
    SQLCHAR message[1024] = {};
    SQLINTEGER nativeError = 0;
    SQLSMALLINT messageLength = 0;

    SQLRETURN ret = SQLGetDiagRecA(
        SQL_HANDLE_STMT,
        stmt,
        1,
        state,
        &nativeError,
        message,
        sizeof(message),
        &messageLength
    );

    cerr << "\nLoi khi " << action << "!\n";

    if (SQL_SUCCEEDED(ret)) {
        cerr << "SQLSTATE: " << state << "\n";
        cerr << "Chi tiet: " << message << "\n";
    }
}

// Ham dem du lieu co tham so MaSV
static bool countStudentData(
    SQLHSTMT stmt,
    const string& sql,
    const string& maSV,
    int& result
) {
    SQLRETURN ret;

    // Chuan bi truy van
    ret = SQLPrepareA(
        stmt,
        (SQLCHAR*)sql.c_str(),
        SQL_NTS
    );

    if (!SQL_SUCCEEDED(ret)) {
        showDashboardError(stmt, "chuan bi truy van");
        return false;
    }

    // Gan tham so MaSV
    SQLLEN inputLength =
        static_cast<SQLLEN>(maSV.size());

    ret = SQLBindParameter(
        stmt,
        1,
        SQL_PARAM_INPUT,
        SQL_C_CHAR,
        SQL_VARCHAR,
        15,
        0,
        (SQLPOINTER)maSV.c_str(),
        static_cast<SQLLEN>(maSV.size() + 1),
        &inputLength
    );

    if (!SQL_SUCCEEDED(ret)) {
        showDashboardError(stmt, "gan tham so MaSV");
        return false;
    }

    // Thuc thi truy van
    ret = SQLExecute(stmt);

    cout << "\nDEBUG MaSV: [" << maSV << "]";
    cout << "\nDEBUG SQLExecute: " << ret << endl;

    if (!SQL_SUCCEEDED(ret)) {
        showDashboardError(stmt, "thuc thi truy van");
        return false;
    }

    // Khai bao bien nhan ket qua
    SQLINTEGER count = 0;
    SQLLEN indicator = 0;

    // Gan cot ket qua
    ret = SQLBindCol(
        stmt,
        1,
        SQL_C_SLONG,
        &count,
        sizeof(count),
        &indicator
    );

    if (!SQL_SUCCEEDED(ret)) {
        showDashboardError(stmt, "gan cot ket qua");
        return false;
    }

    // Lay ket qua
    ret = SQLFetch(stmt);

    cout << "DEBUG SQLFetch: " << ret
         << " | COUNT: " << count << endl;

    if (ret == SQL_SUCCESS ||
        ret == SQL_SUCCESS_WITH_INFO) {

        result = static_cast<int>(count);

        return true;
    }

    showDashboardError(stmt, "lay ket qua");
    return false;
}

bool Dashboard::getStudentData(
    const User& user,
    DashboardData& data
) {
    if (user.maSV.empty()) {
        return false;
    }

    data.tenDangNhap = user.tenDangNhap;
    data.maSV = user.maSV;

    // ========================================
    // 1. LAY DOT DANG KY
    // ========================================

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    SQLRETURN ret = SQLAllocHandle(
        SQL_HANDLE_STMT,
        db.getConnectionHandle(),
        &stmt
    );

    if (!SQL_SUCCEEDED(ret)) {
        return false;
    }

    const char* sqlDot =
        "SELECT TOP 1 MaDot, MaHocKy, TinChiToiDa "
        "FROM dbo.DOT_DANG_KY "
        "WHERE CAST(GETDATE() AS DATE) "
        "BETWEEN NgayBatDau AND NgayKetThuc "
        "ORDER BY NgayBatDau DESC";

    ret = SQLExecDirectA(
        stmt,
        (SQLCHAR*)sqlDot,
        SQL_NTS
    );

    if (SQL_SUCCEEDED(ret)) {
        char maDot[50] = {};
        char maHocKy[50] = {};
        SQLINTEGER gioiHan = 0;

        SQLLEN lenDot = 0;
        SQLLEN lenHocKy = 0;
        SQLLEN lenGioiHan = 0;

        SQLBindCol(
            stmt,
            1,
            SQL_C_CHAR,
            maDot,
            sizeof(maDot),
            &lenDot
        );

        SQLBindCol(
            stmt,
            2,
            SQL_C_CHAR,
            maHocKy,
            sizeof(maHocKy),
            &lenHocKy
        );

        SQLBindCol(
            stmt,
            3,
            SQL_C_SLONG,
            &gioiHan,
            sizeof(gioiHan),
            &lenGioiHan
        );

        ret = SQLFetch(stmt);

        if (ret == SQL_SUCCESS ||
            ret == SQL_SUCCESS_WITH_INFO) {

            data.tenDotDangKy = maDot;
            data.tenHocKy = maHocKy;
            data.gioiHanTinChi = gioiHan;
        }
    }
    else {
        showDashboardError(stmt, "lay dot dang ky");
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    // ========================================
    // 2. DEM SO LOP DA DANG KY
    // ========================================

    SQLHSTMT stmtDangKy = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        db.getConnectionHandle(),
        &stmtDangKy
    ))) {
        return false;
    }

    string sqlDangKy =
    "SELECT COUNT(*) "
    "FROM dbo.DANG_KY_HOC_PHAN "
    "WHERE MaSV = ? "
    "AND TrangThai = ("
    "NCHAR(272) + NCHAR(227) + NCHAR(32) + "
    "NCHAR(273) + NCHAR(259) + NCHAR(110) + "
    "NCHAR(103) + NCHAR(32) + NCHAR(107) + "
    "NCHAR(253))";

    bool okDangKy = countStudentData(
        stmtDangKy,
        sqlDangKy,
        user.maSV,
        data.soLopDaDangKy
    );

    SQLFreeHandle(SQL_HANDLE_STMT, stmtDangKy);

    // ========================================
    // 3. DEM SO LOP DANG CHO
    // ========================================

    SQLHSTMT stmtCho = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        db.getConnectionHandle(),
        &stmtCho
    ))) {
        return false;
    }

    string sqlCho =
    "SELECT COUNT(*) "
    "FROM dbo.DANH_SACH_CHO "
    "WHERE MaSV = ? "
    "AND TrangThai = ("
    "NCHAR(272) + NCHAR(97) + NCHAR(110) + "
    "NCHAR(103) + NCHAR(32) + NCHAR(99) + "
    "NCHAR(104) + NCHAR(7901))";
    bool okCho = countStudentData(
        stmtCho,
        sqlCho,
        user.maSV,
        data.soLopCho
    );

    SQLFreeHandle(SQL_HANDLE_STMT, stmtCho);

    // ========================================
    // 4. TINH TONG TIN CHI
    // ========================================

    SQLHSTMT stmtTinChi = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        db.getConnectionHandle(),
        &stmtTinChi
    ))) {
        return false;
    }

    string sqlTinChi =
    "SELECT ISNULL(SUM(HP.SoTinChi), 0) "
    "FROM dbo.DANG_KY_HOC_PHAN DK "
    "JOIN dbo.LOP_HOC_PHAN LHP "
    "ON DK.MaLHP = LHP.MaLHP "
    "JOIN dbo.HOC_PHAN HP "
    "ON LHP.MaHP = HP.MaHP "
    "WHERE DK.MaSV = ? "
    "AND DK.TrangThai = ("
    "NCHAR(272) + NCHAR(227) + NCHAR(32) + "
    "NCHAR(273) + NCHAR(259) + NCHAR(110) + "
    "NCHAR(103) + NCHAR(32) + NCHAR(107) + "
    "NCHAR(253))";

    bool okTinChi = countStudentData(
        stmtTinChi,
        sqlTinChi,
        user.maSV,
        data.tongTinChi
    );

    SQLFreeHandle(SQL_HANDLE_STMT, stmtTinChi);

    return okDangKy && okCho && okTinChi;
}

void Dashboard::displayStudentDashboard(
    const User& user
) {
    DashboardData data;

    if (!getStudentData(user, data)) {
        cout << "\nKhong the tai day du du lieu trang chu!\n";
        return;
    }

    cout << "\n";
    cout << "============================================\n";
    cout << "             TRANG CHU UNISLOT\n";
    cout << "============================================\n";

    cout << "Xin chao: " << data.tenDangNhap << "\n";
    cout << "Ma sinh vien: " << data.maSV << "\n";

    cout << "--------------------------------------------\n";

    cout << "DOT DANG KY: "
         << (data.tenDotDangKy.empty()
             ? "Khong co dot dang ky"
             : data.tenDotDangKy) << "\n";

    cout << "HOC KY: "
         << (data.tenHocKy.empty()
             ? "Chua co thong tin"
             : data.tenHocKy) << "\n";

    cout << "GIOI HAN TIN CHI: "
         << data.gioiHanTinChi << "\n";

    cout << "--------------------------------------------\n";

    cout << "TONG TIN CHI DA DANG KY: "
         << data.tongTinChi << "\n";

    cout << "SO LOP DA DANG KY: "
         << data.soLopDaDangKy << "\n";

    cout << "SO LOP DANG CHO: "
         << data.soLopCho << "\n";

    cout << "============================================\n";
}
