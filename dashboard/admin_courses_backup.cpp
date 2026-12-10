
#include "admin_courses.h"

#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <utility>

using namespace std;

static wstring toWide(const string& input) {
    if (input.empty()) {
        return L"";
    }

    int size = MultiByteToWideChar(
        CP_UTF8,
        0,
        input.c_str(),
        -1,
        nullptr,
        0
    );

    if (size <= 0) {
        return L"";
    }

    wstring output(size, L'\0');

    MultiByteToWideChar(
        CP_UTF8,
        0,
        input.c_str(),
        -1,
        &output[0],
        size
    );

    output.resize(size - 1);

    return output;
}

static string toUtf8(const SQLWCHAR* input) {
    if (input == nullptr || input[0] == 0) {
        return "";
    }

    const wchar_t* wide =
        reinterpret_cast<const wchar_t*>(input);

    int size = WideCharToMultiByte(
        CP_UTF8,
        0,
        wide,
        -1,
        nullptr,
        0,
        nullptr,
        nullptr
    );

    if (size <= 0) {
        return "";
    }

    string output(size, '\0');

    WideCharToMultiByte(
        CP_UTF8,
        0,
        wide,
        -1,
        &output[0],
        size,
        nullptr,
        nullptr
    );

    output.resize(size - 1);

    return output;
}

static string escapeCourseHTML(const string& value) {
    string result;

    for (char c : value) {
        switch (c) {
        case '&':
            result += "&amp;";
            break;

        case '<':
            result += "&lt;";
            break;

        case '>':
            result += "&gt;";
            break;

        case '"':
            result += "&quot;";
            break;

        case '\'':
            result += "&#39;";
            break;

        default:
            result += c;
            break;
        }
    }

    return result;
}

AdminCourses::AdminCourses(Database& database)
    : db(database) {
}

bool AdminCourses::getCourses(
    const string& keyword,
    vector<AdminCourse>& courses
) {
    courses.clear();

    SQLHDBC connection = db.getConnectionHandle();

    if (connection == SQL_NULL_HDBC) {
        return false;
    }

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    ))) {
        return false;
    }

    const char* query =
        "SELECT "
        "hp.MaHP, "
        "hp.TenHP, "
        "hp.SoTinChi, "
        "hp.MaKhoa, "
        "k.TenKhoa "
        "FROM dbo.HOC_PHAN AS hp "
        "INNER JOIN dbo.KHOA AS k "
        "ON hp.MaKhoa = k.MaKhoa "
        "WHERE hp.MaHP LIKE ? "
        "OR hp.TenHP LIKE ? "
        "OR k.TenKhoa LIKE ? "
        "ORDER BY hp.MaHP";

    if (!SQL_SUCCEEDED(SQLPrepareA(
        stmt,
        (SQLCHAR*)query,
        SQL_NTS
    ))) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    wstring search = toWide("%" + keyword + "%");

    if (search.empty()) {
        search = L"%%";
    }

    SQLLEN searchLength =
        static_cast<SQLLEN>(search.size() * sizeof(wchar_t));

    for (SQLUSMALLINT i = 1; i <= 3; i++) {
        if (!SQL_SUCCEEDED(SQLBindParameter(
            stmt,
            i,
            SQL_PARAM_INPUT,
            SQL_C_WCHAR,
            SQL_WVARCHAR,
            200,
            0,
            (SQLPOINTER)search.c_str(),
            (search.size() + 1) * sizeof(wchar_t),
            &searchLength
        ))) {
            SQLFreeHandle(SQL_HANDLE_STMT, stmt);
            return false;
        }
    }

    if (!SQL_SUCCEEDED(SQLExecute(stmt))) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    while (true) {
        SQLRETURN ret = SQLFetch(stmt);

        if (ret == SQL_NO_DATA) {
            break;
        }

        if (!SQL_SUCCEEDED(ret)) {
            SQLFreeHandle(SQL_HANDLE_STMT, stmt);
            return false;
        }

        SQLCHAR maHP[20] = {};
        SQLWCHAR tenHP[512] = {};

        SQLINTEGER soTinChi = 0;

        SQLCHAR maKhoa[20] = {};
        SQLWCHAR tenKhoa[512] = {};

        SQLLEN len1 = 0;
        SQLLEN len2 = 0;
        SQLLEN len3 = 0;
        SQLLEN len4 = 0;
        SQLLEN len5 = 0;

        if (!SQL_SUCCEEDED(SQLGetData(
            stmt, 1, SQL_C_CHAR,
            maHP, sizeof(maHP), &len1
        )) ||
        !SQL_SUCCEEDED(SQLGetData(
            stmt, 2, SQL_C_WCHAR,
            tenHP, sizeof(tenHP), &len2
        )) ||
        !SQL_SUCCEEDED(SQLGetData(
            stmt, 3, SQL_C_SLONG,
            &soTinChi, sizeof(soTinChi), &len3
        )) ||
        !SQL_SUCCEEDED(SQLGetData(
            stmt, 4, SQL_C_CHAR,
            maKhoa, sizeof(maKhoa), &len4
        )) ||
        !SQL_SUCCEEDED(SQLGetData(
            stmt, 5, SQL_C_WCHAR,
            tenKhoa, sizeof(tenKhoa), &len5
        ))) {
            SQLFreeHandle(SQL_HANDLE_STMT, stmt);
            return false;
        }

        AdminCourse course;

        course.maHP = reinterpret_cast<char*>(maHP);
        course.tenHP = toUtf8(tenHP);
        course.soTinChi = soTinChi;
        course.maKhoa = reinterpret_cast<char*>(maKhoa);
        course.tenKhoa = toUtf8(tenKhoa);

        courses.push_back(course);
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return true;
}

bool AdminCourses::getDepartments(
    vector<pair<string, string>>& departments
) {
    departments.clear();

    SQLHDBC connection = db.getConnectionHandle();

    if (connection == SQL_NULL_HDBC) {
        return false;
    }

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    ))) {
        return false;
    }

    const char* query =
        "SELECT MaKhoa, TenKhoa "
        "FROM dbo.KHOA "
        "ORDER BY MaKhoa";

    SQLRETURN ret = SQLExecDirectA(
        stmt,
        (SQLCHAR*)query,
        SQL_NTS
    );

    if (!SQL_SUCCEEDED(ret)) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    while (true) {
        ret = SQLFetch(stmt);

        if (ret == SQL_NO_DATA) {
            break;
        }

        if (!SQL_SUCCEEDED(ret)) {
            SQLFreeHandle(SQL_HANDLE_STMT, stmt);
            return false;
        }

        SQLCHAR maKhoa[20] = {};
        SQLWCHAR tenKhoa[512] = {};

        SQLLEN len1 = 0;
        SQLLEN len2 = 0;

        if (!SQL_SUCCEEDED(SQLGetData(
            stmt,
            1,
            SQL_C_CHAR,
            maKhoa,
            sizeof(maKhoa),
            &len1
        )) ||
        !SQL_SUCCEEDED(SQLGetData(
            stmt,
            2,
            SQL_C_WCHAR,
            tenKhoa,
            sizeof(tenKhoa),
            &len2
        ))) {
            SQLFreeHandle(SQL_HANDLE_STMT, stmt);
            return false;
        }

        departments.push_back({
            reinterpret_cast<char*>(maKhoa),
            toUtf8(tenKhoa)
        });
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return true;
}

bool AdminCourses::addCourse(
    const AdminCourse& course
) {
    SQLHDBC connection = db.getConnectionHandle();

    if (connection == SQL_NULL_HDBC ||
        course.maHP.empty() ||
        course.tenHP.empty() ||
        course.maKhoa.empty() ||
        course.soTinChi <= 0) {
        return false;
    }

    wstring tenHP = toWide(course.tenHP);

    if (tenHP.empty()) {
        return false;
    }

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    ))) {
        return false;
    }

    const char* query =
        "INSERT INTO dbo.HOC_PHAN "
        "(MaHP, TenHP, SoTinChi, MaKhoa) "
        "VALUES (?, ?, ?, ?)";

    if (!SQL_SUCCEEDED(SQLPrepareA(
        stmt,
        (SQLCHAR*)query,
        SQL_NTS
    ))) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    SQLLEN lenMaHP = SQL_NTS;

    SQLLEN lenTenHP =
        static_cast<SQLLEN>(tenHP.size() * sizeof(wchar_t));

    SQLLEN lenSoTinChi = 0;
    SQLLEN lenMaKhoa = SQL_NTS;

    bool bound =
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 1, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR,
            15, 0,
            (SQLPOINTER)course.maHP.c_str(),
            course.maHP.size() + 1,
            &lenMaHP
        )) &&
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 2, SQL_PARAM_INPUT,
            SQL_C_WCHAR, SQL_WVARCHAR,
            150, 0,
            (SQLPOINTER)tenHP.c_str(),
            (tenHP.size() + 1) * sizeof(wchar_t),
            &lenTenHP
        )) &&
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 3, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            0, 0,
            (SQLPOINTER)&course.soTinChi,
            sizeof(course.soTinChi),
            &lenSoTinChi
        )) &&
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 4, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR,
            10, 0,
            (SQLPOINTER)course.maKhoa.c_str(),
            course.maKhoa.size() + 1,
            &lenMaKhoa
        ));

    if (!bound) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    bool success = SQL_SUCCEEDED(SQLExecute(stmt));

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return success;
}

bool AdminCourses::updateCourse(
    const AdminCourse& course
) {
    SQLHDBC connection = db.getConnectionHandle();

    if (connection == SQL_NULL_HDBC ||
        course.maHP.empty() ||
        course.tenHP.empty() ||
        course.maKhoa.empty() ||
        course.soTinChi <= 0) {
        return false;
    }

    wstring tenHP = toWide(course.tenHP);

    if (tenHP.empty()) {
        return false;
    }

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    ))) {
        return false;
    }

    const char* query =
        "UPDATE dbo.HOC_PHAN "
        "SET TenHP = ?, SoTinChi = ?, MaKhoa = ? "
        "WHERE MaHP = ?";

    if (!SQL_SUCCEEDED(SQLPrepareA(
        stmt,
        (SQLCHAR*)query,
        SQL_NTS
    ))) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    SQLLEN lenTenHP =
        static_cast<SQLLEN>(tenHP.size() * sizeof(wchar_t));

    SQLLEN lenSoTinChi = 0;
    SQLLEN lenMaKhoa = SQL_NTS;
    SQLLEN lenMaHP = SQL_NTS;

    bool bound =
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 1, SQL_PARAM_INPUT,
            SQL_C_WCHAR, SQL_WVARCHAR,
            150, 0,
            (SQLPOINTER)tenHP.c_str(),
            (tenHP.size() + 1) * sizeof(wchar_t),
            &lenTenHP
        )) &&
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 2, SQL_PARAM_INPUT,
            SQL_C_SLONG, SQL_INTEGER,
            0, 0,
            (SQLPOINTER)&course.soTinChi,
            sizeof(course.soTinChi),
            &lenSoTinChi
        )) &&
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 3, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR,
            10, 0,
            (SQLPOINTER)course.maKhoa.c_str(),
            course.maKhoa.size() + 1,
            &lenMaKhoa
        )) &&
        SQL_SUCCEEDED(SQLBindParameter(
            stmt, 4, SQL_PARAM_INPUT,
            SQL_C_CHAR, SQL_VARCHAR,
            15, 0,
            (SQLPOINTER)course.maHP.c_str(),
            course.maHP.size() + 1,
            &lenMaHP
        ));

    if (!bound) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    bool success = SQL_SUCCEEDED(SQLExecute(stmt));

    if (success) {
        SQLLEN affectedRows = 0;
        SQLRowCount(stmt, &affectedRows);
        success = affectedRows > 0;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return success;
}

bool AdminCourses::deleteCourse(
    const string& maHP
) {
    SQLHDBC connection = db.getConnectionHandle();

    if (connection == SQL_NULL_HDBC || maHP.empty()) {
        return false;
    }

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    if (!SQL_SUCCEEDED(SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    ))) {
        return false;
    }

    const char* query =
        "DELETE FROM dbo.HOC_PHAN "
        "WHERE MaHP = ?";

    if (!SQL_SUCCEEDED(SQLPrepareA(
        stmt,
        (SQLCHAR*)query,
        SQL_NTS
    ))) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    SQLLEN indicator = SQL_NTS;

    if (!SQL_SUCCEEDED(SQLBindParameter(
        stmt,
        1,
        SQL_PARAM_INPUT,
        SQL_C_CHAR,
        SQL_VARCHAR,
        15,
        0,
        (SQLPOINTER)maHP.c_str(),
        maHP.size() + 1,
        &indicator
    ))) {
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        return false;
    }

    bool success = SQL_SUCCEEDED(SQLExecute(stmt));

    if (success) {
        SQLLEN affectedRows = 0;
        SQLRowCount(stmt, &affectedRows);
        success = affectedRows > 0;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return success;
}

string AdminCourses::renderHTML(
    const string& adminName,
    const string& keyword,
    const vector<AdminCourse>& courses,
    const vector<pair<string, string>>& departments,
    const string& message
) {
    ostringstream html;

    html << R"(
    <div class="admin-page">
        <div class="page-header">
            <div>
                <h1>Quản lý học phần</h1>
                <p>Thêm, cập nhật, tìm kiếm và xóa học phần</p>
            </div>
        </div>

        <div class="content-card">
            <h2>Thêm học phần mới</h2>

            <form method="POST" action="/admin/courses/add"
                  class="course-form">

                <div class="form-group">
                    <label>Mã học phần</label>
                    <input type="text" name="maHP"
                           maxlength="15" required
                           placeholder="Ví dụ: IT207">
                </div>

                <div class="form-group">
                    <label>Tên học phần</label>
                    <input type="text" name="tenHP"
                           maxlength="150" required
                           placeholder="Nhập tên học phần">
                </div>

                <div class="form-group">
                    <label>Số tín chỉ</label>
                    <input type="number" name="soTinChi"
                           min="1" required
                           placeholder="Ví dụ: 3">
                </div>

                <div class="form-group">
                    <label>Khoa</label>
                    <select name="maKhoa" required>
                        <option value="">-- Chọn khoa --</option>
    )";

    for (const auto& department : departments) {
        html << "<option value=\""
             << escapeCourseHTML(department.first)
             << "\">"
             << escapeCourseHTML(department.second)
             << "</option>";
    }

    html << R"(
                    </select>
                </div>

                <button type="submit" class="primary-btn">
                    Thêm học phần
                </button>
            </form>
        </div>

        <div class="content-card">
            <h2>Danh sách học phần</h2>

            <form method="GET" action="/admin/courses"
                  class="search-form">

                <input type="text" name="keyword"
                       placeholder="Tìm mã học phần, tên học phần hoặc khoa..."
                       value=")";

    html << escapeCourseHTML(keyword);

    html << R"(">

                <button type="submit" class="primary-btn">
                    Tìm kiếm
                </button>

                <a href="/admin/courses" class="secondary-btn">
                    Làm mới
                </a>
            </form>

            <div class="table-wrap">
                <table>
                    <thead>
                        <tr>
                            <th>Mã học phần</th>
                            <th>Tên học phần</th>
                            <th>Số tín chỉ</th>
                            <th>Mã khoa</th>
                            <th>Tên khoa</th>
                            <th>Thao tác</th>
                        </tr>
                    </thead>

                    <tbody>
    )";

    if (courses.empty()) {
        html << R"(
            <tr>
                <td colspan="6" style="text-align:center;">
                    Không tìm thấy học phần
                </td>
            </tr>
        )";
    }

    for (const auto& course : courses) {
        string maHP = escapeCourseHTML(course.maHP);
        string tenHP = escapeCourseHTML(course.tenHP);
        string maKhoa = escapeCourseHTML(course.maKhoa);

        html << "<tr>";

        html << "<td>" << maHP << "</td>";

        html << "<td>"
             << tenHP
             << "</td>";

        html << "<td>"
             << course.soTinChi
             << "</td>";

        html << "<td>"
             << maKhoa
             << "</td>";

        html << "<td>"
             << escapeCourseHTML(course.tenKhoa)
             << "</td>";

        html << "<td>";

        html << "<form method='POST' "
             << "action='/admin/courses/update' "
             << "class='course-edit-form'>";

        html << "<input type='hidden' "
             << "name='maHP' value='"
             << maHP << "'>";

        html << "<input type='text' "
             << "name='tenHP' value='"
             << tenHP << "' required "
             << "maxlength='150'>";

        html << "<input type='number' "
             << "name='soTinChi' value='"
             << course.soTinChi
             << "' min='1' required>";

        html << "<select name='maKhoa' required>";

        for (const auto& department : departments) {
            html << "<option value='"
                 << escapeCourseHTML(department.first)
                 << "'";

            if (department.first == course.maKhoa) {
                html << " selected";
            }

            html << ">"
                 << escapeCourseHTML(department.second)
                 << "</option>";
        }

        html << "</select>";

        html << "<button type='submit' "
             << "class='action-btn'>"
             << "Cập nhật"
             << "</button>";

        html << "</form>";

        html << "<form method='POST' "
             << "action='/admin/courses/delete' "
             << "onsubmit=\"return confirm('Bạn có chắc muốn xóa học phần này?');\">";

        html << "<input type='hidden' "
             << "name='maHP' value='"
             << maHP << "'>";

        html << "<button type='submit' "
             << "class='action-btn danger-btn'>"
             << "Xóa"
             << "</button>";

        html << "</form>";

        html << "</td>";

        html << "</tr>";
    }

    html << R"(
                    </tbody>
                </table>
            </div>
        </div>
    </div>
    )";

    return html.str();
}
