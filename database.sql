

-- =====================================================
-- PROJECT: UniSlot
-- FILE: database.sql
-- DATABASE: UniSlot
-- SQL SERVER
-- =====================================================

-- 1. TAO DATABASE
IF DB_ID(N'UniSlot') IS NULL
BEGIN
    CREATE DATABASE UniSlot;
END
GO

USE UniSlot;
GO

-- =====================================================
-- 2. TAO BANG KHOA
-- =====================================================

IF OBJECT_ID('KHOA', 'U') IS NULL
BEGIN
    CREATE TABLE KHOA
    (
        MaKhoa VARCHAR(10) PRIMARY KEY,
        TenKhoa NVARCHAR(100) NOT NULL
    );
END
GO

-- =====================================================
-- 3. TAO BANG VAI_TRO
-- =====================================================

IF OBJECT_ID('VAI_TRO', 'U') IS NULL
BEGIN
    CREATE TABLE VAI_TRO
    (
        MaVaiTro VARCHAR(10) PRIMARY KEY,
        TenVaiTro NVARCHAR(50) NOT NULL,
        MoTa NVARCHAR(255)
    );
END
GO

-- =====================================================
-- 4. TAO BANG SINH_VIEN
-- =====================================================

IF OBJECT_ID('SINH_VIEN', 'U') IS NULL
BEGIN
    CREATE TABLE SINH_VIEN
    (
        MaSV VARCHAR(20) PRIMARY KEY,
        HoTen NVARCHAR(100) NOT NULL,
        Email VARCHAR(100) UNIQUE NOT NULL,

        MaKhoa VARCHAR(10) NOT NULL,

        CONSTRAINT FK_SINHVIEN_KHOA
        FOREIGN KEY (MaKhoa)
        REFERENCES KHOA(MaKhoa)
    );
END
GO

-- =====================================================
-- 5. TAO BANG GIANG_VIEN
-- =====================================================

IF OBJECT_ID('GIANG_VIEN', 'U') IS NULL
BEGIN
    CREATE TABLE GIANG_VIEN
    (
        MaGV VARCHAR(20) PRIMARY KEY,
        HoTen NVARCHAR(100) NOT NULL,
        Email VARCHAR(100) UNIQUE NOT NULL,

        MaKhoa VARCHAR(10) NOT NULL,

        CONSTRAINT FK_GIANGVIEN_KHOA
        FOREIGN KEY (MaKhoa)
        REFERENCES KHOA(MaKhoa)
    );
END
GO

-- =====================================================
-- 6. TAO BANG TAI_KHOAN
-- =====================================================

IF OBJECT_ID('TAI_KHOAN', 'U') IS NULL
BEGIN
    CREATE TABLE TAI_KHOAN
    (
        MaTaiKhoan INT IDENTITY(1,1) PRIMARY KEY,

        TenDangNhap VARCHAR(50) NOT NULL UNIQUE,

        MatKhauHash VARCHAR(64) NOT NULL,

        TrangThai BIT NOT NULL DEFAULT 1,

        MaVaiTro VARCHAR(10) NOT NULL,

        MaSV VARCHAR(20) NULL,

        MaGV VARCHAR(20) NULL,

        CONSTRAINT FK_TAIKHOAN_VAITRO
        FOREIGN KEY (MaVaiTro)
        REFERENCES VAI_TRO(MaVaiTro),

        CONSTRAINT FK_TAIKHOAN_SINHVIEN
        FOREIGN KEY (MaSV)
        REFERENCES SINH_VIEN(MaSV),

        CONSTRAINT FK_TAIKHOAN_GIANGVIEN
        FOREIGN KEY (MaGV)
        REFERENCES GIANG_VIEN(MaGV),

        CONSTRAINT CK_TAIKHOAN_DOITUONG
        CHECK (MaSV IS NULL OR MaGV IS NULL)
    );
END
GO

-- Moi sinh vien chi co toi da mot tai khoan
IF NOT EXISTS (
    SELECT 1 FROM sys.indexes
    WHERE name = 'UQ_TAIKHOAN_MASV'
)
BEGIN
    CREATE UNIQUE INDEX UQ_TAIKHOAN_MASV
    ON TAI_KHOAN(MaSV)
    WHERE MaSV IS NOT NULL;
END
GO

-- Moi giang vien chi co toi da mot tai khoan
IF NOT EXISTS (
    SELECT 1 FROM sys.indexes
    WHERE name = 'UQ_TAIKHOAN_MAGV'
)
BEGIN
    CREATE UNIQUE INDEX UQ_TAIKHOAN_MAGV
    ON TAI_KHOAN(MaGV)
    WHERE MaGV IS NOT NULL;
END
GO

-- =====================================================
-- 7. TAO BANG HOC_KY
-- =====================================================

IF OBJECT_ID('HOC_KY', 'U') IS NULL
BEGIN
    CREATE TABLE HOC_KY
    (
        MaHocKy VARCHAR(10) PRIMARY KEY,
        TenHocKy NVARCHAR(50) NOT NULL,
        NamHoc VARCHAR(20) NOT NULL
    );
END
GO

-- =====================================================
-- 8. TAO BANG DOT_DANG_KY
-- =====================================================

IF OBJECT_ID('DOT_DANG_KY', 'U') IS NULL
BEGIN
    CREATE TABLE DOT_DANG_KY
    (
        MaDot VARCHAR(10) PRIMARY KEY,

        NgayBatDau DATE NOT NULL,
        NgayKetThuc DATE NOT NULL,

        TrangThai NVARCHAR(30) NOT NULL,

        TinChiToiDa INT NOT NULL,

        MaHocKy VARCHAR(10) NOT NULL,

        CONSTRAINT FK_DOTDANGKY_HOCKY
        FOREIGN KEY (MaHocKy)
        REFERENCES HOC_KY(MaHocKy),

        CONSTRAINT CK_DOTDANGKY_NGAY
        CHECK (NgayKetThuc >= NgayBatDau),

        CONSTRAINT CK_DOTDANGKY_TINCHI
        CHECK (TinChiToiDa > 0)
    );
END
GO

-- =====================================================
-- 9. TAO BANG HOC_PHAN
-- =====================================================

IF OBJECT_ID('HOC_PHAN', 'U') IS NULL
BEGIN
    CREATE TABLE HOC_PHAN
    (
        MaHP VARCHAR(20) PRIMARY KEY,

        TenHP NVARCHAR(150) NOT NULL,

        SoTinChi INT NOT NULL,

        MaKhoa VARCHAR(10) NOT NULL,

        CONSTRAINT FK_HOCPHAN_KHOA
        FOREIGN KEY (MaKhoa)
        REFERENCES KHOA(MaKhoa),

        CONSTRAINT CK_HOCPHAN_TINCHI
        CHECK (SoTinChi > 0)
    );
END
GO

-- =====================================================
-- 10. TAO BANG LOP_HOC_PHAN
-- =====================================================

IF OBJECT_ID('LOP_HOC_PHAN', 'U') IS NULL
BEGIN
    CREATE TABLE LOP_HOC_PHAN
    (
        MaLHP VARCHAR(20) PRIMARY KEY,

        SiSoToiDa INT NOT NULL,

        SiSoToiThieu INT NOT NULL,

        SiSoHienTai INT NOT NULL DEFAULT 0,

        TrangThai NVARCHAR(30) NOT NULL,

        MaHP VARCHAR(20) NOT NULL,

        MaGV VARCHAR(20) NOT NULL,

        MaDot VARCHAR(10) NOT NULL,

        CONSTRAINT FK_LOPHP_HOCPHAN
        FOREIGN KEY (MaHP)
        REFERENCES HOC_PHAN(MaHP),

        CONSTRAINT FK_LOPHP_GIANGVIEN
        FOREIGN KEY (MaGV)
        REFERENCES GIANG_VIEN(MaGV),

        CONSTRAINT FK_LOPHP_DOTDANGKY
        FOREIGN KEY (MaDot)
        REFERENCES DOT_DANG_KY(MaDot),

        CONSTRAINT CK_LOPHP_SISO
        CHECK (
            SiSoToiDa > 0
            AND SiSoToiThieu >= 0
            AND SiSoHienTai >= 0
            AND SiSoHienTai <= SiSoToiDa
            AND SiSoToiThieu <= SiSoToiDa
        )
    );
END
GO

-- =====================================================
-- 11. TAO BANG LICH_HOC
-- =====================================================

IF OBJECT_ID('LICH_HOC', 'U') IS NULL
BEGIN
    CREATE TABLE LICH_HOC
    (
        MaLich INT IDENTITY(1,1) PRIMARY KEY,

        Thu INT NOT NULL,

        TietBD INT NOT NULL,

        TietKT INT NOT NULL,

        Phong NVARCHAR(50) NOT NULL,

        MaLHP VARCHAR(20) NOT NULL,

        CONSTRAINT FK_LICHHOC_LOPHP
        FOREIGN KEY (MaLHP)
        REFERENCES LOP_HOC_PHAN(MaLHP),

        CONSTRAINT CK_LICHHOC_THU
        CHECK (Thu BETWEEN 2 AND 8),

        CONSTRAINT CK_LICHHOC_TIET
        CHECK (
            TietBD > 0
            AND TietKT >= TietBD
        )
    );
END
GO

-- =====================================================
-- 12. TAO BANG DANG_KY_HOC_PHAN
-- =====================================================

IF OBJECT_ID('DANG_KY_HOC_PHAN', 'U') IS NULL
BEGIN
    CREATE TABLE DANG_KY_HOC_PHAN
    (
        MaDangKy INT IDENTITY(1,1) PRIMARY KEY,

        NgayDangKy DATETIME2 NOT NULL DEFAULT SYSDATETIME(),

        TrangThai NVARCHAR(30) NOT NULL,

        MaSV VARCHAR(20) NOT NULL,

        MaLHP VARCHAR(20) NOT NULL,

        CONSTRAINT FK_DANGKY_SINHVIEN
        FOREIGN KEY (MaSV)
        REFERENCES SINH_VIEN(MaSV),

        CONSTRAINT FK_DANGKY_LOPHP
        FOREIGN KEY (MaLHP)
        REFERENCES LOP_HOC_PHAN(MaLHP),

        CONSTRAINT UQ_DANGKY_SV_LOP
        UNIQUE (MaSV, MaLHP)
    );
END
GO

-- =====================================================
-- 13. TAO BANG DANH_SACH_CHO
-- =====================================================

IF OBJECT_ID('DANH_SACH_CHO', 'U') IS NULL
BEGIN
    CREATE TABLE DANH_SACH_CHO
    (
        MaCho INT IDENTITY(1,1) PRIMARY KEY,

        ThuTuCho INT NOT NULL,

        ThoiDiemVao DATETIME2 NOT NULL DEFAULT SYSDATETIME(),

        TrangThai NVARCHAR(30) NOT NULL,

        MaSV VARCHAR(20) NOT NULL,

        MaLHP VARCHAR(20) NOT NULL,

        CONSTRAINT FK_DSC_SINHVIEN
        FOREIGN KEY (MaSV)
        REFERENCES SINH_VIEN(MaSV),

        CONSTRAINT FK_DSC_LOPHP
        FOREIGN KEY (MaLHP)
        REFERENCES LOP_HOC_PHAN(MaLHP),

        CONSTRAINT UQ_DSC_SV_LOP
        UNIQUE (MaSV, MaLHP),

        CONSTRAINT CK_DSC_THUTU
        CHECK (ThuTuCho > 0)
    );
END
GO

-- =====================================================
-- 14. TAO BANG KET_QUA_HOC_TAP
-- =====================================================

IF OBJECT_ID('KET_QUA_HOC_TAP', 'U') IS NULL
BEGIN
    CREATE TABLE KET_QUA_HOC_TAP
    (
        MaKQ INT IDENTITY(1,1) PRIMARY KEY,

        DiemTongKet DECIMAL(4,2),

        KetQua NVARCHAR(30),

        NgayCapNhat DATE,

        MaSV VARCHAR(20) NOT NULL,

        MaHP VARCHAR(20) NOT NULL,

        CONSTRAINT FK_KQ_SINHVIEN
        FOREIGN KEY (MaSV)
        REFERENCES SINH_VIEN(MaSV),

        CONSTRAINT FK_KQ_HOCPHAN
        FOREIGN KEY (MaHP)
        REFERENCES HOC_PHAN(MaHP),

        CONSTRAINT UQ_KQ_SV_HP
        UNIQUE (MaSV, MaHP),

        CONSTRAINT CK_KQ_DIEM
        CHECK (
            DiemTongKet IS NULL
            OR (DiemTongKet BETWEEN 0 AND 10)
        )
    );
END
GO

-- =====================================================
-- 15. TAO BANG TIEN_QUYET
-- =====================================================

IF OBJECT_ID('TIEN_QUYET', 'U') IS NULL
BEGIN
    CREATE TABLE TIEN_QUYET
    (
        MaHP VARCHAR(20) NOT NULL,

        MaHP_TienQuyet VARCHAR(20) NOT NULL,

        CONSTRAINT PK_TIENQUYET
        PRIMARY KEY (MaHP, MaHP_TienQuyet),

        CONSTRAINT FK_TQ_HOCPHAN
        FOREIGN KEY (MaHP)
        REFERENCES HOC_PHAN(MaHP),

        CONSTRAINT FK_TQ_HOCPHAN_TRUOC
        FOREIGN KEY (MaHP_TienQuyet)
        REFERENCES HOC_PHAN(MaHP),

        CONSTRAINT CK_TIENQUYET_KHACNHAU
        CHECK (MaHP <> MaHP_TienQuyet)
    );
END
GO

-- =====================================================
-- 16. DU LIEU MAU: KHOA
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM KHOA WHERE MaKhoa = 'CNTT')
BEGIN
    INSERT INTO KHOA VALUES
    ('CNTT', N'Khoa Công nghệ thông tin'),
    ('KT', N'Khoa Kinh tế'),
    ('NN', N'Khoa Ngoại ngữ');
END
GO

-- =====================================================
-- 17. DU LIEU MAU: VAI_TRO
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM VAI_TRO WHERE MaVaiTro = 'SV')
BEGIN
    INSERT INTO VAI_TRO VALUES
    ('SV', N'Sinh viên', N'Tài khoản sinh viên'),
    ('GV', N'Giảng viên', N'Tài khoản giảng viên'),
    ('ADMIN', N'Quản trị viên', N'Quản lý hệ thống');
END
GO

-- =====================================================
-- 18. DU LIEU MAU: SINH_VIEN
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM SINH_VIEN WHERE MaSV = 'SV001')
BEGIN
    INSERT INTO SINH_VIEN
    (MaSV, HoTen, Email, MaKhoa)
    VALUES
    ('SV001', N'Nguyễn Văn An', 'sv001@unislot.edu.vn', 'CNTT'),
    ('SV002', N'Trần Thị Bình', 'sv002@unislot.edu.vn', 'CNTT'),
    ('SV003', N'Lê Minh Tuấn', 'sv003@unislot.edu.vn', 'CNTT'),
    ('SV004', N'Phạm Ngọc Mai', 'sv004@unislot.edu.vn', 'CNTT'),
    ('SV005', N'Hoàng Gia Huy', 'sv005@unislot.edu.vn', 'CNTT'),
    ('SV006', N'Võ Thanh Tâm', 'sv006@unislot.edu.vn', 'CNTT');
END
GO

-- =====================================================
-- 19. DU LIEU MAU: GIANG_VIEN
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM GIANG_VIEN WHERE MaGV = 'GV001')
BEGIN
    INSERT INTO GIANG_VIEN
    (MaGV, HoTen, Email, MaKhoa)
    VALUES
    ('GV001', N'Nguyễn Văn Hùng', 'gv001@unislot.edu.vn', 'CNTT'),
    ('GV002', N'Trần Thị Lan', 'gv002@unislot.edu.vn', 'CNTT'),
    ('GV003', N'Lê Quốc Bảo', 'gv003@unislot.edu.vn', 'CNTT');
END
GO

-- =====================================================
-- 20. DU LIEU MAU: TAI_KHOAN
-- Mat khau demo: 123456
-- SHA2_256
-- =====================================================

IF NOT EXISTS (
    SELECT 1 FROM TAI_KHOAN
    WHERE TenDangNhap = 'sv001'
)
BEGIN
    INSERT INTO TAI_KHOAN
    (
        TenDangNhap,
        MatKhauHash,
        TrangThai,
        MaVaiTro,
        MaSV
    )
    VALUES
    (
        'sv001',
        CONVERT(VARCHAR(64), HASHBYTES('SHA2_256', '123456'), 2),
        1,
        'SV',
        'SV001'
    );
END
GO

IF NOT EXISTS (
    SELECT 1 FROM TAI_KHOAN
    WHERE TenDangNhap = 'gv001'
)
BEGIN
    INSERT INTO TAI_KHOAN
    (
        TenDangNhap,
        MatKhauHash,
        TrangThai,
        MaVaiTro,
        MaGV
    )
    VALUES
    (
        'gv001',
        CONVERT(VARCHAR(64), HASHBYTES('SHA2_256', '123456'), 2),
        1,
        'GV',
        'GV001'
    );
END
GO

-- =====================================================
-- 21. DU LIEU MAU: HOC_KY
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM HOC_KY WHERE MaHocKy = 'HK1_2627')
BEGIN
    INSERT INTO HOC_KY VALUES
    ('HK1_2627', N'Học kỳ 1', '2026-2027'),
    ('HK2_2627', N'Học kỳ 2', '2026-2027');
END
GO

-- =====================================================
-- 22. DU LIEU MAU: DOT_DANG_KY
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM DOT_DANG_KY WHERE MaDot = 'DOT01')
BEGIN
    INSERT INTO DOT_DANG_KY
    VALUES
    (
        'DOT01',
        '2026-11-25',
        '2026-12-15',
        N'Đang mở',
        24,
        'HK1_2627'
    ),
    (
        'DOT02',
        '2027-01-05',
        '2027-01-20',
        N'Chưa mở',
        24,
        'HK2_2627'
    );
END
GO

-- =====================================================
-- 23. DU LIEU MAU: HOC_PHAN
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM HOC_PHAN WHERE MaHP = 'IT201')
BEGIN
    INSERT INTO HOC_PHAN
    (MaHP, TenHP, SoTinChi, MaKhoa)
    VALUES
    ('IT201', N'Cơ sở lập trình', 3, 'CNTT'),
    ('IT202', N'Lập trình hướng đối tượng', 3, 'CNTT'),
    ('IT203', N'Cơ sở dữ liệu', 3, 'CNTT'),
    ('IT204', N'Cấu trúc dữ liệu và giải thuật', 4, 'CNTT'),
    ('IT205', N'Phân tích và thiết kế hệ thống', 3, 'CNTT'),
    ('IT206', N'Lập trình Web', 3, 'CNTT'),
    ('IT207', N'Mạng máy tính', 3, 'CNTT');
END
GO

-- =====================================================
-- 24. DU LIEU MAU: TIEN_QUYET
-- =====================================================

IF NOT EXISTS (
    SELECT 1 FROM TIEN_QUYET
    WHERE MaHP = 'IT202'
      AND MaHP_TienQuyet = 'IT201'
)
BEGIN
    INSERT INTO TIEN_QUYET
    VALUES
    ('IT202', 'IT201'),
    ('IT204', 'IT201'),
    ('IT205', 'IT203'),
    ('IT206', 'IT201');
END
GO

-- =====================================================
-- 25. DU LIEU MAU: LOP_HOC_PHAN
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM LOP_HOC_PHAN WHERE MaLHP = 'IT201.01')
BEGIN
    INSERT INTO LOP_HOC_PHAN
    (
        MaLHP,
        SiSoToiDa,
        SiSoToiThieu,
        SiSoHienTai,
        TrangThai,
        MaHP,
        MaGV,
        MaDot
    )
    VALUES
    ('IT201.01', 40, 10, 40, N'Đã đầy', 'IT201', 'GV001', 'DOT01'),
    ('IT201.02', 40, 10, 25, N'Đang mở', 'IT201', 'GV002', 'DOT01'),
    ('IT202.01', 35, 10, 20, N'Đang mở', 'IT202', 'GV001', 'DOT01'),
    ('IT202.02', 35, 10, 35, N'Đã đầy', 'IT202', 'GV002', 'DOT01'),
    ('IT203.01', 40, 10, 15, N'Đang mở', 'IT203', 'GV003', 'DOT01'),
    ('IT204.01', 35, 10, 30, N'Đang mở', 'IT204', 'GV001', 'DOT01'),
    ('IT205.01', 30, 10, 30, N'Đã đầy', 'IT205', 'GV002', 'DOT01'),
    ('IT206.01', 40, 10, 12, N'Đang mở', 'IT206', 'GV003', 'DOT01'),
    ('IT207.01', 40, 10, 0, N'Chưa mở', 'IT207', 'GV001', 'DOT01');
END
GO

-- =====================================================
-- 26. DU LIEU MAU: LICH_HOC
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM LICH_HOC)
BEGIN
    INSERT INTO LICH_HOC
    (Thu, TietBD, TietKT, Phong, MaLHP)
    VALUES
    (2, 1, 3, N'A101', 'IT201.01'),
    (4, 4, 6, N'A102', 'IT201.02'),
    (3, 1, 3, N'B201', 'IT202.01'),
    (5, 4, 6, N'B202', 'IT202.02'),
    (2, 7, 9, N'C301', 'IT203.01'),
    (4, 1, 4, N'C302', 'IT204.01'),
    (6, 1, 3, N'A201', 'IT205.01'),
    (3, 4, 6, N'B301', 'IT206.01'),
    (5, 1, 3, N'C101', 'IT207.01');
END
GO

-- =====================================================
-- 27. DU LIEU MAU: DANG_KY_HOC_PHAN
-- =====================================================

IF NOT EXISTS (
    SELECT 1 FROM DANG_KY_HOC_PHAN
    WHERE MaSV = 'SV001'
      AND MaLHP = 'IT201.01'
)
BEGIN
    INSERT INTO DANG_KY_HOC_PHAN
    (NgayDangKy, TrangThai, MaSV, MaLHP)
    VALUES
    (SYSDATETIME(), N'Đã xác nhận', 'SV001', 'IT201.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV002', 'IT201.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV003', 'IT201.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV001', 'IT203.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV004', 'IT203.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV005', 'IT203.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV001', 'IT202.01'),
    (SYSDATETIME(), N'Đã xác nhận', 'SV002', 'IT202.01');
END
GO

-- =====================================================
-- 28. DU LIEU MAU: DANH_SACH_CHO
-- =====================================================

IF NOT EXISTS (
    SELECT 1 FROM DANH_SACH_CHO
    WHERE MaSV = 'SV004'
      AND MaLHP = 'IT201.01'
)
BEGIN
    INSERT INTO DANH_SACH_CHO
    (ThuTuCho, TrangThai, MaSV, MaLHP)
    VALUES
    (1, N'Đang chờ', 'SV004', 'IT201.01'),
    (2, N'Đang chờ', 'SV005', 'IT201.01'),
    (1, N'Đang chờ', 'SV006', 'IT202.02');
END
GO

-- =====================================================
-- 29. DU LIEU MAU: KET_QUA_HOC_TAP
-- =====================================================

IF NOT EXISTS (SELECT 1 FROM KET_QUA_HOC_TAP)
BEGIN
    INSERT INTO KET_QUA_HOC_TAP
    (DiemTongKet, KetQua, NgayCapNhat, MaSV, MaHP)
    VALUES
    (8.5, N'Đạt', '2026-06-20', 'SV001', 'IT201'),
    (7.5, N'Đạt', '2026-06-20', 'SV002', 'IT201'),
    (9.0, N'Đạt', '2026-06-20', 'SV003', 'IT201'),
    (6.5, N'Đạt', '2026-06-20', 'SV004', 'IT201'),
    (8.0, N'Đạt', '2026-06-20', 'SV005', 'IT201');
END
GO

-- =====================================================
-- 30. KIEM TRA DU LIEU
-- =====================================================

PRINT N'=====================================';
PRINT N'KHOI TAO DATABASE UNISLOT HOAN TAT';
PRINT N'=====================================';

SELECT * FROM KHOA;
SELECT * FROM VAI_TRO;
SELECT * FROM SINH_VIEN;
SELECT * FROM GIANG_VIEN;
SELECT * FROM TAI_KHOAN;
SELECT * FROM HOC_KY;
SELECT * FROM DOT_DANG_KY;
SELECT * FROM HOC_PHAN;
SELECT * FROM TIEN_QUYET;
SELECT * FROM LOP_HOC_PHAN;
SELECT * FROM LICH_HOC;
SELECT * FROM DANG_KY_HOC_PHAN;
SELECT * FROM DANH_SACH_CHO;
SELECT * FROM KET_QUA_HOC_TAP;
GO
