
#include "StagingArea.h"
#include <stdexcept>

StagedFile::StagedFile(
    const std::string& filePath,
    const File& sourceFile)
    : path(filePath), file(sourceFile)
{
}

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

    // اگر فایل قبلاً وجود دارد، به‌روزرسانی شود
    for (StagedFile& staged : stagedFiles)
    {
        if (staged.path == path)
        {
            staged.file = file;
            return;
        }
    }

    stagedFiles.push_back(StagedFile(path, file));
}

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

void StagingArea::markDeleted(const std::string& path)
{
    if (path.empty())
    {
        throw std::runtime_error("File path cannot be empty!");
    }

    // حذف فایل از Snapshot آماده‌شده
    for (auto it = stagedFiles.begin();
         it != stagedFiles.end(); ++it)
    {
        if (it->path == path)
        {
            stagedFiles.erase(it);
            break;
        }
    }

    // ثبت مسیر حذف‌شده
    if (!isDeleted(path))
    {
        deletedPaths.push_back(path);
    }
}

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

const std::vector<StagedFile>&
StagingArea::getStagedFiles() const
{
    return stagedFiles;
}

const std::vector<std::string>&
StagingArea::getDeletedPaths() const
{
    return deletedPaths;
}

void StagingArea::setFiles(
    const std::vector<StagedFile>& files)
{
    stagedFiles = files;
    deletedPaths.clear();
}

void StagingArea::clear()
{
    stagedFiles.clear();
    deletedPaths.clear();
}
void StagingArea::resetFile(const std::string& path)
{
    // حذف فایل از Staging
    removeFileFromStage:
    for (auto it = stagedFiles.begin();
         it != stagedFiles.end(); ++it)
    {
        if (it->path == path)
        {
            stagedFiles.erase(it);
            break;
        }
    }

    // حذف علامت حذف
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