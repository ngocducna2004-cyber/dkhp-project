
#include "registration.h"

#include <windows.h>
#include <sql.h>
#include <sqlext.h>

#include <iostream>
#include <string>
#include <cctype>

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

static void printDiagnostics(
    SQLSMALLINT handleType,
    SQLHANDLE handle
) {
    if (handle == SQL_NULL_HANDLE) {
        return;
    }

    SQLWCHAR state[6] = {};
    SQLINTEGER nativeError = 0;
    SQLWCHAR message[2048] = {};
    SQLSMALLINT length = 0;

    for (SQLSMALLINT record = 1; ; record++) {

        SQLRETURN result = SQLGetDiagRecW(
            handleType,
            handle,
            record,
            state,
            &nativeError,
            message,
            2048,
            &length
        );

        if (result != SQL_SUCCESS &&
            result != SQL_SUCCESS_WITH_INFO) {
            break;
        }

        char stateText[6] = {};

        for (int i = 0; i < 5; i++) {
            stateText[i] = static_cast<char>(state[i]);
        }

        int size = WideCharToMultiByte(
            CP_UTF8,
            0,
            message,
            length,
            nullptr,
            0,
            nullptr,
            nullptr
        );

        string errorText(size, '\0');

        if (size > 0) {
            WideCharToMultiByte(
                CP_UTF8,
                0,
                message,
                length,
                &errorText[0],
                size,
                nullptr,
                nullptr
            );
        }

        cout << "SQLSTATE: " << stateText << '\n';
        cout << "Ma loi: " << nativeError << '\n';
        cout << "Noi dung: " << errorText << '\n';
    }
}

static bool executeSQL(
    SQLHDBC connection,
    const string& sql,
    SQLLEN* affectedRows = nullptr
) {
    SQLHSTMT stmt = SQL_NULL_HSTMT;

    SQLRETURN result = SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    );

    if (!SQL_SUCCEEDED(result)) {
        cout << "\nKhong the tao SQL statement.\n";

        printDiagnostics(
            SQL_HANDLE_DBC,
            connection
        );

        return false;
    }

    wstring wideSQL = toWide(sql);

    if (wideSQL.empty()) {
        cout << "Khong the chuyen doi cau lenh SQL.\n";

        SQLFreeHandle(SQL_HANDLE_STMT, stmt);

        return false;
    }

    result = SQLExecDirectW(
        stmt,
        reinterpret_cast<SQLWCHAR*>(&wideSQL[0]),
        SQL_NTS
    );

    if (result != SQL_SUCCESS &&
        result != SQL_SUCCESS_WITH_INFO &&
        result != SQL_NO_DATA) {

        cout << "\n========== CHI TIET LOI SQL ==========\n";
        cout << "Ket qua SQLExecDirectW: " << result << "\n";

        printDiagnostics(
            SQL_HANDLE_STMT,
            stmt
        );

        printDiagnostics(
            SQL_HANDLE_DBC,
            connection
        );

        cout << "=====================================\n";

        SQLFreeHandle(SQL_HANDLE_STMT, stmt);

        return false;
    }

    if (affectedRows != nullptr) {

        SQLRETURN rowResult = SQLRowCount(
            stmt,
            affectedRows
        );

        if (!SQL_SUCCEEDED(rowResult)) {

            cout << "Khong lay duoc so dong bi anh huong.\n";

            printDiagnostics(
                SQL_HANDLE_STMT,
                stmt
            );

            SQLFreeHandle(SQL_HANDLE_STMT, stmt);

            return false;
        }
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return true;
}

static bool getInt(
    SQLHDBC connection,
    const string& sql,
    int& value
) {
    SQLHSTMT stmt = SQL_NULL_HSTMT;

    SQLRETURN result = SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    );

    if (!SQL_SUCCEEDED(result)) {

        cout << "Khong the tao SQL statement.\n";

        printDiagnostics(
            SQL_HANDLE_DBC,
            connection
        );

        return false;
    }

    wstring wideSQL = toWide(sql);

    if (wideSQL.empty()) {

        cout << "Khong the chuyen doi cau lenh SQL.\n";

        SQLFreeHandle(SQL_HANDLE_STMT, stmt);

        return false;
    }

    result = SQLExecDirectW(
        stmt,
        reinterpret_cast<SQLWCHAR*>(&wideSQL[0]),
        SQL_NTS
    );

    if (!SQL_SUCCEEDED(result)) {

        cout << "\n========== LOI TRUY VAN SELECT ==========\n";

        printDiagnostics(
            SQL_HANDLE_STMT,
            stmt
        );

        printDiagnostics(
            SQL_HANDLE_DBC,
            connection
        );

        cout << "=========================================\n";

        SQLFreeHandle(SQL_HANDLE_STMT, stmt);

        return false;
    }

    result = SQLFetch(stmt);

    if (!SQL_SUCCEEDED(result)) {

        cout << "Khong lay duoc du lieu truy van.\n";

        printDiagnostics(
            SQL_HANDLE_STMT,
            stmt
        );

        SQLFreeHandle(SQL_HANDLE_STMT, stmt);

        return false;
    }

    SQLINTEGER number = 0;
    SQLLEN indicator = 0;

    result = SQLGetData(
        stmt,
        1,
        SQL_C_SLONG,
        &number,
        sizeof(number),
        &indicator
    );

    if (!SQL_SUCCEEDED(result) ||
        indicator == SQL_NULL_DATA) {

        cout << "Khong doc duoc gia tri so nguyen.\n";

        printDiagnostics(
            SQL_HANDLE_STMT,
            stmt
        );

        SQLFreeHandle(SQL_HANDLE_STMT, stmt);

        return false;
    }

    value = static_cast<int>(number);

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    return true;
}

static bool validClassCode(const string& code) {

    if (code.empty() || code.length() > 20) {
        return false;
    }

    for (unsigned char c : code) {

        if (!isalnum(c) && c != '.') {
            return false;
        }
    }

    return true;
}

Registration::Registration(Database& database)
    : db(database) {
}

bool Registration::registerCourse(
    const User& user,
    const string& maLHP
) {

    SQLHDBC connection = db.getConnectionHandle();

    if (!db.isConnected() ||
        connection == SQL_NULL_HDBC) {

        cout << "Chua ket noi co so du lieu.\n";

        return false;
    }

    if (user.maSV.empty()) {

        cout << "Tai khoan hien tai khong phai sinh vien.\n";

        return false;
    }

    if (!validClassCode(maLHP)) {

        cout << "Ma lop hoc phan khong hop le.\n";

        return false;
    }

    SQLRETURN result = SQLSetConnectAttr(
        connection,
        SQL_ATTR_TXN_ISOLATION,
        (SQLPOINTER)SQL_TXN_SERIALIZABLE,
        0
    );

    if (!SQL_SUCCEEDED(result)) {

        cout << "Khong the thiet lap muc SERIALIZABLE.\n";

        printDiagnostics(
            SQL_HANDLE_DBC,
            connection
        );

        return false;
    }

    result = SQLSetConnectAttr(
        connection,
        SQL_ATTR_AUTOCOMMIT,
        (SQLPOINTER)SQL_AUTOCOMMIT_OFF,
        0
    );

    if (!SQL_SUCCEEDED(result)) {

        cout << "Khong the bat dau transaction.\n";

        printDiagnostics(
            SQL_HANDLE_DBC,
            connection
        );

        return false;
    }

    bool transactionFinished = false;

    auto rollback = [&]() {

        if (!transactionFinished) {

            SQLEndTran(
                SQL_HANDLE_DBC,
                connection,
                SQL_ROLLBACK
            );

            transactionFinished = true;
        }

        SQLSetConnectAttr(
            connection,
            SQL_ATTR_AUTOCOMMIT,
            (SQLPOINTER)SQL_AUTOCOMMIT_ON,
            0
        );
    };

    auto commit = [&]() -> bool {

        SQLRETURN commitResult = SQLEndTran(
            SQL_HANDLE_DBC,
            connection,
            SQL_COMMIT
        );

        if (!SQL_SUCCEEDED(commitResult)) {

            cout << "Khong the commit transaction.\n";

            printDiagnostics(
                SQL_HANDLE_DBC,
                connection
            );

            SQLEndTran(
                SQL_HANDLE_DBC,
                connection,
                SQL_ROLLBACK
            );

            transactionFinished = true;

            SQLSetConnectAttr(
                connection,
                SQL_ATTR_AUTOCOMMIT,
                (SQLPOINTER)SQL_AUTOCOMMIT_ON,
                0
            );

            return false;
        }

        transactionFinished = true;

        SQLSetConnectAttr(
            connection,
            SQL_ATTR_AUTOCOMMIT,
            (SQLPOINTER)SQL_AUTOCOMMIT_ON,
            0
        );

        return true;
    };

    string maSV = user.maSV;

    int soDot = 0;

    string sqlDot =
        "SELECT COUNT(*) "
        "FROM dbo.DOT_DANG_KY "
        "WHERE CAST(GETDATE() AS DATE) "
        "BETWEEN NgayBatDau AND NgayKetThuc";

    if (!getInt(connection, sqlDot, soDot)) {
        rollback();
        return false;
    }

    if (soDot != 1) {

        cout << "Khong co hoac co nhieu dot dang ky dang hoat dong.\n";

        rollback();

        return false;
    }

    int soLop = 0;

    string sqlLop =
        "SELECT COUNT(*) "
        "FROM dbo.LOP_HOC_PHAN L "
        "JOIN dbo.DOT_DANG_KY D ON L.MaDot = D.MaDot "
        "WHERE L.MaLHP = '" + maLHP + "' "
        "AND L.TrangThai = N'Đang mở' "
        "AND CAST(GETDATE() AS DATE) "
        "BETWEEN D.NgayBatDau AND D.NgayKetThuc";

    if (!getInt(connection, sqlLop, soLop)) {
        rollback();
        return false;
    }

    if (soLop != 1) {

        cout << "Lop khong ton tai, khong thuoc dot dang ky hoac da dong.\n";

        rollback();

        return false;
    }

    int daDangKy = 0;

    string sqlDaDangKy =
        "SELECT COUNT(*) "
        "FROM dbo.DANG_KY_HOC_PHAN "
        "WHERE MaSV = '" + maSV + "' "
        "AND MaLHP = '" + maLHP + "'";

    if (!getInt(connection, sqlDaDangKy, daDangKy)) {
        rollback();
        return false;
    }

    if (daDangKy > 0) {

        cout << "Ban da dang ky lop hoc phan nay.\n";

        rollback();

        return false;
    }

    int daCho = 0;

    string sqlDaCho =
        "SELECT COUNT(*) "
        "FROM dbo.DANH_SACH_CHO "
        "WHERE MaSV = '" + maSV + "' "
        "AND MaLHP = '" + maLHP + "' "
        "AND TrangThai = N'Đang chờ'";

    if (!getInt(connection, sqlDaCho, daCho)) {
        rollback();
        return false;
    }

    if (daCho > 0) {

        cout << "Ban da co trong danh sach cho cua lop nay.\n";

        rollback();

        return false;
    }

    int thieuTienQuyet = 0;

    string sqlTienQuyet =
        "SELECT COUNT(*) "
        "FROM dbo.TIEN_QUYET T "
        "JOIN dbo.LOP_HOC_PHAN L ON L.MaHP = T.MaHP "
        "WHERE L.MaLHP = '" + maLHP + "' "
        "AND NOT EXISTS ("
        " SELECT 1 "
        " FROM dbo.KET_QUA_HOC_TAP K "
        " WHERE K.MaSV = '" + maSV + "' "
        " AND K.MaHP = T.MaHPTienQuyet "
        " AND K.KetQua = N'Đạt'"
        ")";

    if (!getInt(connection, sqlTienQuyet, thieuTienQuyet)) {
        rollback();
        return false;
    }

    if (thieuTienQuyet > 0) {

        cout << "Ban chua dat hoc phan tien quyet.\n";

        rollback();

        return false;
    }

    int soTinChi = 0;
    int gioiHanTinChi = 0;

    string sqlTinChi =
        "SELECT H.SoTinChi "
        "FROM dbo.LOP_HOC_PHAN L "
        "JOIN dbo.HOC_PHAN H ON L.MaHP = H.MaHP "
        "WHERE L.MaLHP = '" + maLHP + "'";

    string sqlGioiHan =
        "SELECT D.TinChiToiDa "
        "FROM dbo.LOP_HOC_PHAN L "
        "JOIN dbo.DOT_DANG_KY D ON L.MaDot = D.MaDot "
        "WHERE L.MaLHP = '" + maLHP + "' "
        "AND CAST(GETDATE() AS DATE) "
        "BETWEEN D.NgayBatDau AND D.NgayKetThuc";

    if (!getInt(connection, sqlTinChi, soTinChi) ||
        !getInt(connection, sqlGioiHan, gioiHanTinChi)) {

        cout << "Khong lay duoc thong tin tin chi.\n";

        rollback();

        return false;
    }

    int tongTinChi = 0;

    string sqlTongTinChi =
        "SELECT ISNULL(SUM(H.SoTinChi), 0) "
        "FROM dbo.DANG_KY_HOC_PHAN DK "
        "JOIN dbo.LOP_HOC_PHAN L ON DK.MaLHP = L.MaLHP "
        "JOIN dbo.HOC_PHAN H ON L.MaHP = H.MaHP "
        "WHERE DK.MaSV = '" + maSV + "' "
        "AND L.MaDot = ("
        " SELECT TOP 1 MaDot "
        " FROM dbo.DOT_DANG_KY "
        " WHERE CAST(GETDATE() AS DATE) "
        " BETWEEN NgayBatDau AND NgayKetThuc"
        ") "
        "AND DK.TrangThai = N'Đã đăng ký'";

    if (!getInt(connection, sqlTongTinChi, tongTinChi)) {
        rollback();
        return false;
    }

    if (tongTinChi + soTinChi > gioiHanTinChi) {

        cout << "Ban da vuot qua gioi han tin chi.\n";

        rollback();

        return false;
    }

    int trungLich = 0;

    string sqlTrungLich =
        "SELECT COUNT(*) "
        "FROM dbo.LICH_HOC L1 "
        "JOIN dbo.LICH_HOC L2 ON L1.Thu = L2.Thu "
        "JOIN dbo.DANG_KY_HOC_PHAN DK ON L2.MaLHP = DK.MaLHP "
        "WHERE L1.MaLHP = '" + maLHP + "' "
        "AND DK.MaSV = '" + maSV + "' "
        "AND DK.TrangThai = N'Đã đăng ký' "
        "AND L1.TietBD <= L2.TietKT "
        "AND L2.TietBD <= L1.TietKT";

    if (!getInt(connection, sqlTrungLich, trungLich)) {
        rollback();
        return false;
    }

    if (trungLich > 0) {

        cout << "Lop hoc bi trung lich voi lop ban da dang ky.\n";

        rollback();

        return false;
    }

    SQLLEN affectedRows = 0;

    string sqlCapNhatSiSo =
        "UPDATE dbo.LOP_HOC_PHAN "
        "SET SiSoHienTai = SiSoHienTai + 1 "
        "WHERE MaLHP = '" + maLHP + "' "
        "AND SiSoHienTai < SiSoToiDa";

    if (!executeSQL(
        connection,
        sqlCapNhatSiSo,
        &affectedRows
    )) {
        rollback();
        return false;
    }

    if (affectedRows == 1) {

        string sqlInsert =
            "INSERT INTO dbo.DANG_KY_HOC_PHAN "
            "(MaSV, MaLHP, TrangThai) "
            "VALUES ('" + maSV + "', '" + maLHP +
            "', N'Đã đăng ký')";

        if (!executeSQL(connection, sqlInsert)) {
            rollback();
            return false;
        }

        if (!commit()) {
            return false;
        }

        cout << "\nDANG KY HOC PHAN THANH CONG!\n";
        cout << "Ma lop: " << maLHP << "\n";
        cout << "So tin chi: " << soTinChi << "\n";

        return true;
    }

    SQLLEN affectedRowsCho = 0;

    string sqlCapNhatCho =
        "UPDATE dbo.DANH_SACH_CHO "
        "SET ThuTuCho = ("
        "    SELECT ISNULL(MAX(ThuTuCho), 0) + 1 "
        "    FROM dbo.DANH_SACH_CHO "
        "    WHERE MaLHP = '" + maLHP + "'"
        "), "
        "TrangThai = N'Đang chờ', "
        "ThoiDiemVao = SYSDATETIME() "
        "WHERE MaSV = '" + maSV + "' "
        "AND MaLHP = '" + maLHP + "'";

    if (!executeSQL(
        connection,
        sqlCapNhatCho,
        &affectedRowsCho
    )) {
        rollback();
        return false;
    }

    if (affectedRowsCho == 0) {

        string sqlThemCho =
            "INSERT INTO dbo.DANH_SACH_CHO "
            "(MaCho, ThuTuCho, ThoiDiemVao, TrangThai, MaSV, MaLHP) "
            "SELECT "
            "LEFT(REPLACE(CONVERT(varchar(36), NEWID()), '-', ''), 15), "
            "ISNULL(MAX(ThuTuCho), 0) + 1, "
            "SYSDATETIME(), "
            "N'Đang chờ', "
            "'" + maSV + "', "
            "'" + maLHP + "' "
            "FROM dbo.DANH_SACH_CHO "
            "WHERE MaLHP = '" + maLHP + "'";

        if (!executeSQL(connection, sqlThemCho)) {
            rollback();
            return false;
        }
    }

    if (!commit()) {
        return false;
    }

    cout << "\nLOP DA DAY!\n";
    cout << "Ban da duoc them vao danh sach cho.\n";

    return true;
}

void Registration::displayRegistrationMenu(const User& user) {

    string maLHP;

    cout << "\n====================================\n";
    cout << "       DANG KY HOC PHAN UNISLOT\n";
    cout << "====================================\n";

    cout << "Nhap ma lop hoc phan can dang ky.\n";
    cout << "Nhap 0 de quay lai.\n";

    while (true) {

        cout << "\nMa lop hoc phan: ";

        cin >> maLHP;

        if (maLHP == "0") {
            break;
        }

        registerCourse(user, maLHP);
    }
}

bool Registration::cancelRegistration(
    const User& user,
    const string& maLHP
) {
    SQLHDBC connection = db.getConnectionHandle();

    if (!db.isConnected() || connection == SQL_NULL_HDBC) {
        cout << "Chua ket noi co so du lieu.\n";
        return false;
    }

    if (user.maSV.empty()) {
        cout << "Tai khoan hien tai khong phai sinh vien.\n";
        return false;
    }

    if (!validClassCode(maLHP)) {
        cout << "Ma lop hoc phan khong hop le.\n";
        return false;
    }

    SQLRETURN result = SQLSetConnectAttr(
        connection,
        SQL_ATTR_TXN_ISOLATION,
        (SQLPOINTER)SQL_TXN_SERIALIZABLE,
        0
    );

    if (!SQL_SUCCEEDED(result)) {
        printDiagnostics(SQL_HANDLE_DBC, connection);
        return false;
    }

    result = SQLSetConnectAttr(
        connection,
        SQL_ATTR_AUTOCOMMIT,
        (SQLPOINTER)SQL_AUTOCOMMIT_OFF,
        0
    );

    if (!SQL_SUCCEEDED(result)) {
        printDiagnostics(SQL_HANDLE_DBC, connection);
        return false;
    }

    bool finished = false;

    auto rollback = [&]() {
        if (!finished) {
            SQLEndTran(SQL_HANDLE_DBC, connection, SQL_ROLLBACK);
            finished = true;
        }

        SQLSetConnectAttr(
            connection,
            SQL_ATTR_AUTOCOMMIT,
            (SQLPOINTER)SQL_AUTOCOMMIT_ON,
            0
        );
    };

    auto commit = [&]() -> bool {
        SQLRETURN r = SQLEndTran(
            SQL_HANDLE_DBC,
            connection,
            SQL_COMMIT
        );

        if (!SQL_SUCCEEDED(r)) {
            printDiagnostics(SQL_HANDLE_DBC, connection);
            SQLEndTran(SQL_HANDLE_DBC, connection, SQL_ROLLBACK);
            finished = true;

            SQLSetConnectAttr(
                connection,
                SQL_ATTR_AUTOCOMMIT,
                (SQLPOINTER)SQL_AUTOCOMMIT_ON,
                0
            );

            return false;
        }

        finished = true;

        SQLSetConnectAttr(
            connection,
            SQL_ATTR_AUTOCOMMIT,
            (SQLPOINTER)SQL_AUTOCOMMIT_ON,
            0
        );

        return true;
    };

    string maSV = user.maSV;

    int soDangKy = 0;

    string sqlKiemTra =
        "SELECT COUNT(*) "
        "FROM dbo.DANG_KY_HOC_PHAN "
        "WHERE MaSV = '" + maSV + "' "
        "AND MaLHP = '" + maLHP + "' "
        "AND TrangThai = N'Đã đăng ký'";

    if (!getInt(connection, sqlKiemTra, soDangKy)) {
        rollback();
        return false;
    }

    if (soDangKy == 0) {
        cout << "Ban chua dang ky lop hoc phan nay.\n";
        rollback();
        return false;
    }

    string sqlXoa =
        "DELETE FROM dbo.DANG_KY_HOC_PHAN "
        "WHERE MaSV = '" + maSV + "' "
        "AND MaLHP = '" + maLHP + "' "
        "AND TrangThai = N'Đã đăng ký'";

    SQLLEN soDongXoa = 0;

    if (!executeSQL(connection, sqlXoa, &soDongXoa) ||
        soDongXoa != 1) {
        cout << "Khong the huy dang ky hoc phan.\n";
        rollback();
        return false;
    }

    string sqlGiamSiSo =
        "UPDATE dbo.LOP_HOC_PHAN "
        "SET SiSoHienTai = SiSoHienTai - 1 "
        "WHERE MaLHP = '" + maLHP + "' "
        "AND SiSoHienTai > 0";

    SQLLEN soDongCapNhat = 0;

    if (!executeSQL(connection, sqlGiamSiSo, &soDongCapNhat) ||
        soDongCapNhat != 1) {
        cout << "Khong the cap nhat si so lop.\n";
        rollback();
        return false;
    }

    SQLHSTMT stmt = SQL_NULL_HSTMT;

    result = SQLAllocHandle(
        SQL_HANDLE_STMT,
        connection,
        &stmt
    );

    if (!SQL_SUCCEEDED(result)) {
        printDiagnostics(SQL_HANDLE_DBC, connection);
        rollback();
        return false;
    }

    string sqlTimNguoiCho =
        "SELECT TOP 1 MaCho, MaSV "
        "FROM dbo.DANH_SACH_CHO WITH (UPDLOCK, ROWLOCK) "
        "WHERE MaLHP = '" + maLHP + "' "
        "AND TrangThai = N'Đang chờ' "
        "ORDER BY ThuTuCho ASC, ThoiDiemVao ASC";

    wstring wideSQL = toWide(sqlTimNguoiCho);

    result = SQLExecDirectW(
        stmt,
        reinterpret_cast<SQLWCHAR*>(&wideSQL[0]),
        SQL_NTS
    );

    if (!SQL_SUCCEEDED(result)) {
        printDiagnostics(SQL_HANDLE_STMT, stmt);
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        rollback();
        return false;
    }

    result = SQLFetch(stmt);

    bool coNguoiCho = (result == SQL_SUCCESS ||
                       result == SQL_SUCCESS_WITH_INFO);

    string maCho;
    string maSVCho;

    if (coNguoiCho) {
        char bufferMaCho[32] = {};
        char bufferMaSV[32] = {};

        SQLLEN indicatorMaCho = 0;
        SQLLEN indicatorMaSV = 0;

        SQLRETURN r1 = SQLGetData(
            stmt,
            1,
            SQL_C_CHAR,
            bufferMaCho,
            sizeof(bufferMaCho),
            &indicatorMaCho
        );

        SQLRETURN r2 = SQLGetData(
            stmt,
            2,
            SQL_C_CHAR,
            bufferMaSV,
            sizeof(bufferMaSV),
            &indicatorMaSV
        );

        if (!SQL_SUCCEEDED(r1) || !SQL_SUCCEEDED(r2)) {
            printDiagnostics(SQL_HANDLE_STMT, stmt);
            SQLFreeHandle(SQL_HANDLE_STMT, stmt);
            rollback();
            return false;
        }

        maCho = bufferMaCho;
        maSVCho = bufferMaSV;
    }
    else if (result != SQL_NO_DATA) {
        printDiagnostics(SQL_HANDLE_STMT, stmt);
        SQLFreeHandle(SQL_HANDLE_STMT, stmt);
        rollback();
        return false;
    }

    SQLFreeHandle(SQL_HANDLE_STMT, stmt);

    if (coNguoiCho) {

        string sqlThemDangKy =
            "INSERT INTO dbo.DANG_KY_HOC_PHAN "
            "(MaSV, MaLHP, TrangThai) "
            "VALUES ('" + maSVCho + "', '" + maLHP +
            "', N'Đã đăng ký')";

        if (!executeSQL(connection, sqlThemDangKy)) {
            rollback();
            return false;
        }

        string sqlCapNhatCho =
            "UPDATE dbo.DANH_SACH_CHO "
            "SET TrangThai = N'Đã chuyển' "
            "WHERE MaCho = '" + maCho + "' "
            "AND TrangThai = N'Đang chờ'";

        SQLLEN soDongCho = 0;

        if (!executeSQL(
            connection,
            sqlCapNhatCho,
            &soDongCho
        ) || soDongCho != 1) {
            rollback();
            return false;
        }

        string sqlTangSiSo =
            "UPDATE dbo.LOP_HOC_PHAN "
            "SET SiSoHienTai = SiSoHienTai + 1 "
            "WHERE MaLHP = '" + maLHP + "' "
            "AND SiSoHienTai < SiSoToiDa";

        SQLLEN soDongTang = 0;

        if (!executeSQL(
            connection,
            sqlTangSiSo,
            &soDongTang
        ) || soDongTang != 1) {
            rollback();
            return false;
        }
    }

    if (!commit()) {
        return false;
    }

    cout << "\nHUY DANG KY THANH CONG!\n";
    cout << "Ma lop hoc phan: " << maLHP << "\n";

    if (coNguoiCho) {
        cout << "Da chuyen sinh vien " << maSVCho
             << " tu danh sach cho vao lop.\n";
    }
    else {
        cout << "Khong co sinh vien trong danh sach cho.\n";
    }

    return true;
}

void Registration::displayCancelRegistrationMenu(
    const User& user
) {
    string maLHP;

    cout << "\n====================================\n";
    cout << "          HUY DANG KY HOC PHAN\n";
    cout << "====================================\n";
    cout << "Nhap ma lop hoc phan muon huy.\n";
    cout << "Nhap 0 de quay lai.\n";

    while (true) {
        cout << "\nMa lop hoc phan: ";
        cin >> maLHP;

        if (maLHP == "0") {
            break;
        }

        cancelRegistration(user, maLHP);
    }
}
