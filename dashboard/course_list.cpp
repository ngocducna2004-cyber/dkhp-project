
#include "course_list.h"

#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>

using namespace std;

static wstring toWide(const string& input) {
    if (input.empty()) {
        return L"";
    }

    int size = MultiByteToWideChar(
        CP_UTF8, 0, input.c_str(), -1, nullptr, 0
    );

    if (size <= 0) {
        return L"";
    }

    wstring result(size - 1, L'\0');

    MultiByteToWideChar(
        CP_UTF8, 0, input.c_str(), -1, &result[0], size
    );

    return result;
}

static string toUTF8(const SQLWCHAR* input) {
    if (input == nullptr || input[0] == 0) {
        return "";
    }

    const wchar_t* wide =
        reinterpret_cast<const wchar_t*>(input);

    int size = WideCharToMultiByte(
        CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr
    );

    if (size <= 0) {
        return "";
    }

    string result(size - 1, '\0');

    WideCharToMultiByte(
        CP_UTF8, 0, wide, -1, &result[0], size,
        nullptr, nullptr
    );

    return result;
}

static bool getOpenClassesImpl(
    Database& db,
    vector<CourseInfo>& courses,
    const string& maSV
) {
    courses.clear();

    SQLHDBC connection =
        static_cast<SQLHDBC>(db.getConnectionHandle());

    if (connection == SQL_NULL_HDBC) {
        cerr << "Khong co ket noi co so du lieu.\n";
        return false;
    }

    SQLHSTMT statement = SQL_NULL_HSTMT;

    SQLRETURN ret = SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &statement
    );

    if (!SQL_SUCCEEDED(ret)) {
        cerr << "Khong the tao SQL statement.\n";
        return false;
    }

    wstring sql =
        L"SELECT "
        L"LHP.MaLHP, "
        L"HP.TenHP, "
        L"HP.SoTinChi, "
        L"GV.HoTen, "
        L"LHP.SiSoHienTai, "
        L"LHP.SiSoToiDa, "
        L"LHP.TrangThai, ";

    if (maSV.empty()) {
        sql += L"CAST(0 AS INT) AS DaDangKy ";
    }
    else {
        sql +=
            L"CASE WHEN EXISTS ("
            L"SELECT 1 "
            L"FROM dbo.DANG_KY_HOC_PHAN DK "
            L"WHERE DK.MaSV = N'" + toWide(maSV) + L"' "
            L"AND DK.MaLHP = LHP.MaLHP "
            L"AND DK.TrangThai = N'\u0110\u00E3 \u0111\u0103ng k\u00FD'"
            L") THEN 1 ELSE 0 END AS DaDangKy ";
    }

    sql +=
        L"FROM dbo.LOP_HOC_PHAN LHP "
        L"INNER JOIN dbo.HOC_PHAN HP "
        L"ON LHP.MaHP = HP.MaHP "
        L"INNER JOIN dbo.GIANG_VIEN GV "
        L"ON LHP.MaGV = GV.MaGV "
        L"INNER JOIN dbo.DOT_DANG_KY D "
        L"ON LHP.MaDot = D.MaDot "
        L"WHERE LHP.TrangThai = N'\u0110ang m\u1EDF' "
        L"AND D.TrangThai = N'\u0110ang m\u1EDF' "
        L"AND CAST(GETDATE() AS DATE) "
        L"BETWEEN D.NgayBatDau AND D.NgayKetThuc "
        L"ORDER BY LHP.MaLHP";

    ret = SQLExecDirectW(
        statement,
        reinterpret_cast<SQLWCHAR*>(&sql[0]),
        SQL_NTS
    );

    if (!SQL_SUCCEEDED(ret)) {
        SQLWCHAR errorMessage[1024] = {};
        SQLINTEGER nativeError = 0;
        SQLSMALLINT textLength = 0;

        SQLGetDiagRecW(
            SQL_HANDLE_STMT,
            statement,
            1,
            nullptr,
            &nativeError,
            errorMessage,
            1024,
            &textLength
        );

        cerr << "Loi truy van danh sach hoc phan: "
             << toUTF8(errorMessage) << '\n';

        SQLFreeHandle(SQL_HANDLE_STMT, statement);
        return false;
    }

    while (true) {
        ret = SQLFetch(statement);

        if (ret == SQL_NO_DATA) {
            break;
        }

        if (!SQL_SUCCEEDED(ret)) {
            cerr << "Loi khi doc du lieu hoc phan.\n";
            SQLFreeHandle(SQL_HANDLE_STMT, statement);
            courses.clear();
            return false;
        }

        SQLWCHAR maLHP[64] = {};
        SQLWCHAR tenHP[512] = {};
        SQLINTEGER soTinChi = 0;
        SQLWCHAR hoTenGV[256] = {};
        SQLINTEGER siSoHienTai = 0;
        SQLINTEGER siSoToiDa = 0;
        SQLWCHAR trangThai[128] = {};
        SQLINTEGER daDangKy = 0;

        SQLLEN indicator = 0;

        SQLGetData(
            statement, 1, SQL_C_WCHAR,
            maLHP, sizeof(maLHP), &indicator
        );

        SQLGetData(
            statement, 2, SQL_C_WCHAR,
            tenHP, sizeof(tenHP), &indicator
        );

        SQLGetData(
            statement, 3, SQL_C_SLONG,
            &soTinChi, 0, &indicator
        );

        SQLGetData(
            statement, 4, SQL_C_WCHAR,
            hoTenGV, sizeof(hoTenGV), &indicator
        );

        SQLGetData(
            statement, 5, SQL_C_SLONG,
            &siSoHienTai, 0, &indicator
        );

        SQLGetData(
            statement, 6, SQL_C_SLONG,
            &siSoToiDa, 0, &indicator
        );

        SQLGetData(
            statement, 7, SQL_C_WCHAR,
            trangThai, sizeof(trangThai), &indicator
        );

        SQLGetData(
            statement, 8, SQL_C_SLONG,
            &daDangKy, 0, &indicator
        );

        CourseInfo course;

        course.maLHP = toUTF8(maLHP);
        course.tenHP = toUTF8(tenHP);
        course.soTinChi = static_cast<int>(soTinChi);
        course.hoTenGV = toUTF8(hoTenGV);
        course.siSoHienTai = static_cast<int>(siSoHienTai);
        course.siSoToiDa = static_cast<int>(siSoToiDa);
        course.trangThai = toUTF8(trangThai);
        course.daDangKy = (daDangKy == 1);

        courses.push_back(course);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, statement);

    return true;
}

CourseList::CourseList(Database& database)
    : db(database) {
}

bool CourseList::getOpenClasses(
    vector<CourseInfo>& courses
) {
    return getOpenClassesImpl(db, courses, "");
}

bool CourseList::getOpenClasses(
    vector<CourseInfo>& courses,
    const string& maSV
) {
    if (maSV.empty()) {
        courses.clear();
        return false;
    }

    return getOpenClassesImpl(db, courses, maSV);
}

void CourseList::displayOpenClasses() {
    vector<CourseInfo> courses;

    if (!getOpenClasses(courses)) {
        cout << "\nKhong the lay danh sach lop hoc phan.\n";
        return;
    }

    if (courses.empty()) {
        cout << "\nHien tai khong co lop hoc phan nao dang mo.\n";
        return;
    }

    cout << "\n";
    cout << "================ DANH SACH LOP HOC PHAN ================\n\n";

    cout << left
         << setw(15) << "Ma lop"
         << setw(35) << "Ten hoc phan"
         << setw(10) << "Tin chi"
         << setw(25) << "Giang vien"
         << setw(15) << "Si so"
         << "Trang thai\n";

    cout << string(115, '-') << '\n';

    for (const auto& course : courses) {
        string siSo =
            to_string(course.siSoHienTai) + "/" +
            to_string(course.siSoToiDa);

        cout << left
             << setw(15) << course.maLHP
             << setw(35) << course.tenHP
             << setw(10) << course.soTinChi
             << setw(25) << course.hoTenGV
             << setw(15) << siSo
             << course.trangThai
             << '\n';
    }

    cout << string(115, '-') << '\n';

    cout << "Tong so lop hoc phan: "
         << courses.size() << '\n';
}
