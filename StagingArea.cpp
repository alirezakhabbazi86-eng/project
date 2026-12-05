
#include "StagingArea.h"
#include <stdexcept>

// سازنده فایل آماده ثبت
StagedFile::StagedFile(
    const std::string& filePath,
    const File& sourceFile)
    : path(filePath), file(sourceFile)
{
}

// اضافه کردن فایل به Staging Area
void StagingArea::addFile(
    const std::string& path,
    const File& file)
{
    if (path.empty())
    {
        throw std::runtime_error("File path cannot be empty.");
    }

    // بررسی وجود فایل در Staging Area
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

// حذف فایل از Staging Area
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

    throw std::runtime_error("File is not staged.");
}

// دریافت فایل های آماده ثبت
const std::vector<StagedFile>&
StagingArea::getStagedFiles() const
{
    return stagedFiles;
}

// خالی کردن Staging Area
void StagingArea::clear()
{
    stagedFiles.clear();
}
