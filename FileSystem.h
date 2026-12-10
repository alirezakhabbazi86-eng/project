
#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <string>
#include <vector>
#include "Directory.h"
#include "StagingArea.h"

// بررسی معتبر بودن نام فایل یا پوشه
bool isValidName(const std::string& name);

class FileSystem
{
private:
    Directory root;
    std::vector<std::string> currentPath;

    // پیدا کردن پوشه بر اساس مسیر
    Directory* resolveDirectory(
        const std::vector<std::string>& path
    );

    // پیدا کردن پوشه فعلی
    Directory* getCurrentDirectory();

public:
    // سازنده
    FileSystem();

    // نمایش مسیر فعلی
    std::string pwd() const;

    // تغییر مسیر
    void changeDirectory(const std::string& path);

    // ساخت پوشه
    void createDirectory(const std::string& name);

    // نمایش فایل‌ها و پوشه‌ها
    std::vector<std::string> list();

    // ساخت فایل
    void createFile(const std::string& name);

    // جایگزین کردن محتوای فایل
    void writeFile(
        const std::string& name,
        const std::string& content
    );

    // اضافه کردن محتوا به انتهای فایل
    void appendToFile(
        const std::string& name,
        const std::string& content
    );

    // خواندن محتوای فایل
    std::vector<std::string> readFile(
        const std::string& name
    );

    // حذف فایل
    void removeFile(const std::string& name);

    // اضافه کردن یک فایل به Staging
    void gitAdd(
        const std::string& name,
        StagingArea& stagingArea,
        const std::vector<StagedFile>& lastSnapshot
    );

    // دریافت فایل‌های پوشه فعلی و زیرپوشه‌ها
    std::vector<StagedFile> getAllFiles() const;

    // دریافت تمام فایل‌های موجود در مخزن از ریشه
    std::vector<StagedFile> getAllFilesFromRoot() const;

    // بازگرداندن فایل از Staging
    void gitReset(
        const std::string& name,
        StagingArea& stagingArea,
        const std::vector<StagedFile>& lastSnapshot
    );

    // بازگرداندن Snapshot
    void restoreSnapshot(
        const std::vector<StagedFile>& previousSnapshot,
        const std::vector<StagedFile>& targetSnapshot
    );

    // اضافه کردن تمام فایل‌ها به Staging
    void gitAddAll(
        StagingArea& stagingArea,
        const std::vector<StagedFile>& lastSnapshot
    );

    // پیدا کردن پوشه به صورت const
    const Directory* resolveDirectory(
        const std::vector<std::string>& path
    ) const;
};

#endif
