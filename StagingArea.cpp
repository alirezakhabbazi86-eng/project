
#include "StagingArea.h"
#include <stdexcept>

// سازنده StagedFile
StagedFile::StagedFile(
    const std::string& filePath,
    const File& sourceFile)
    : path(filePath), file(sourceFile)
{
}

// مقایسه دو فایل آماده‌شده
bool StagedFile::operator==(const StagedFile& other) const
{
    return path == other.path &&
           file == other.file;
}

// اضافه کردن فایل به Staging
void StagingArea::addFile(
    const std::string& path,
    const File& file)
{
    if (path.empty())
    {
        throw std::runtime_error("File path cannot be empty!");
    }

    // حذف علامت حذف قبلی
    for (auto it = deletedPaths.begin();
         it != deletedPaths.end(); ++it)
    {
        if (*it == path)
        {
            deletedPaths.erase(it);
            break;
        }
    }

    // به‌روزرسانی فایل موجود
    for (StagedFile& staged : stagedFiles)
    {
        if (staged.path == path)
        {
            staged.file = file;
            return;
        }
    }

    // اضافه کردن فایل جدید
    stagedFiles.push_back(StagedFile(path, file));
}

// حذف فایل از Staging
void StagingArea::removeFile(const std::string& path)
{
    for (auto it = stagedFiles.begin();
         it != stagedFiles.end(); ++it)
    {
        if (it->path == path)
        {
            stagedFiles.erase(it);
            return;
        }
    }

    throw std::runtime_error("File is not staged!");
}

// ثبت حذف فایل
void StagingArea::markDeleted(const std::string& path)
{
    if (path.empty())
    {
        throw std::runtime_error("File path cannot be empty!");
    }

    for (auto it = stagedFiles.begin();
         it != stagedFiles.end(); ++it)
    {
        if (it->path == path)
        {
            stagedFiles.erase(it);
            break;
        }
    }

    if (!isDeleted(path))
    {
        deletedPaths.push_back(path);
    }
}

// بررسی حذف شدن فایل
bool StagingArea::isDeleted(const std::string& path) const
{
    for (const std::string& deleted : deletedPaths)
    {
        if (deleted == path)
        {
            return true;
        }
    }

    return false;
}

// دریافت فایل‌های آماده‌شده
const std::vector<StagedFile>&
StagingArea::getStagedFiles() const
{
    return stagedFiles;
}

// دریافت مسیرهای حذف‌شده
const std::vector<std::string>&
StagingArea::getDeletedPaths() const
{
    return deletedPaths;
}

// تنظیم فایل‌های Staging
void StagingArea::setFiles(
    const std::vector<StagedFile>& files)
{
    stagedFiles = files;
    deletedPaths.clear();
}

// پاک کردن کامل Staging
void StagingArea::clear()
{
    stagedFiles.clear();
    deletedPaths.clear();
}

// بازگرداندن یک فایل از حالت Stage
void StagingArea::resetFile(const std::string& path)
{
    for (auto it = stagedFiles.begin();
         it != stagedFiles.end(); ++it)
    {
        if (it->path == path)
        {
            stagedFiles.erase(it);
            break;
        }
    }

    for (auto it = deletedPaths.begin();
         it != deletedPaths.end(); ++it)
    {
        if (*it == path)
        {
            deletedPaths.erase(it);
            break;
        }
    }
}
