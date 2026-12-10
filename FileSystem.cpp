
#include "FileSystem.h"
#include <stdexcept>
#include <algorithm>
#include <cctype>

// بررسی معتبر بودن نام فایل یا پوشه
bool isValidName(const std::string& name)
{
    if (name.empty() || name == "." || name == "..")
        return false;

    for (char ch : name)
    {
        if (!std::isalnum(static_cast<unsigned char>(ch)) &&
            ch != '-' && ch != '_' && ch != '.')
            return false;
    }

    return true;
}

// سازنده
FileSystem::FileSystem()
    : root("/"), currentPath()
{
}

// پیدا کردن پوشه بر اساس مسیر
Directory* FileSystem::resolveDirectory(
    const std::vector<std::string>& path)
{
    Directory* current = &root;

    for (const std::string& part : path)
    {
        current = current->findDirectory(part);

        if (current == nullptr)
            return nullptr;
    }

    return current;
}
const Directory* FileSystem::resolveDirectory(
    const std::vector<std::string>& path) const
{
    const Directory* current = &root;

    for (const std::string& directoryName : path)
    {
        bool found = false;

        for (const Directory& directory : current->getDirectories())
        {
            if (directory.getName() == directoryName)
            {
                current = &directory;
                found = true;
                break;
            }
        }

        if (!found)
        {
            return nullptr;
        }
    }

    return current;
}

// پیدا کردن پوشه فعلی
Directory* FileSystem::getCurrentDirectory()
{
    return resolveDirectory(currentPath);
}

// نمایش مسیر فعلی
std::string FileSystem::pwd() const
{
    std::string result;

    for (const std::string& part : currentPath)
        result += "/" + part;

    return result.empty() ? "/" : result;
}

// تغییر مسیر
void FileSystem::changeDirectory(const std::string& path)
{
    if (path.empty())
        throw std::runtime_error("Path cannot be empty.");

    std::vector<std::string> newPath;

    if (path[0] != '/')
        newPath = currentPath;

    std::string part;

    for (size_t i = 0; i <= path.size(); ++i)
    {
        if (i == path.size() || path[i] == '/')
        {
            if (part == "..")
            {
                if (!newPath.empty())
                    newPath.pop_back();
            }
            else if (!part.empty() && part != ".")
            {
                newPath.push_back(part);
            }

            part.clear();
        }
        else
        {
            part += path[i];
        }
    }

    if (resolveDirectory(newPath) == nullptr)
        throw std::runtime_error("Directory does not exist.");

    currentPath = newPath;
}

// ساخت پوشه
void FileSystem::createDirectory(const std::string& name)
{
    if (!isValidName(name))
        throw std::runtime_error("Invalid directory name.");

    getCurrentDirectory()->addDirectory(Directory(name));
}

// نمایش فایل‌ها و پوشه‌ها
std::vector<std::string> FileSystem::list()
{
    Directory* current = getCurrentDirectory();
    std::vector<std::string> result;

    for (const File& file : current->getFiles())
        result.push_back(file.getName());

    for (const Directory& directory : current->getDirectories())
        result.push_back(directory.getName() + "/");

    std::sort(result.begin(), result.end());

    return result;
}

// ساخت فایل
void FileSystem::createFile(const std::string& name)
{
    if (!isValidName(name))
        throw std::runtime_error("Invalid file name.");

    Directory* current = getCurrentDirectory();

    if (current->findFile(name) != nullptr)
        return;

    current->addFile(File(name));
}

// جایگزین کردن محتوای فایل
void FileSystem::writeFile(
    const std::string& name,
    const std::string& content)
{
    if (!isValidName(name))
        throw std::runtime_error("Invalid file name.");

    Directory* current = getCurrentDirectory();
    File* file = current->findFile(name);

    if (file == nullptr)
    {
        createFile(name);
        file = current->findFile(name);
    }

    file->setContent({content});
}

// اضافه کردن محتوا به انتهای فایل
void FileSystem::appendToFile(
    const std::string& name,
    const std::string& content)
{
    if (!isValidName(name))
        throw std::runtime_error("Invalid file name.");

    Directory* current = getCurrentDirectory();
    File* file = current->findFile(name);

    if (file == nullptr)
    {
        createFile(name);
        file = current->findFile(name);
    }

    std::vector<std::string> newContent = file->getContent();
    newContent.push_back(content);
    file->setContent(newContent);
}

// خواندن محتوای فایل
std::vector<std::string> FileSystem::readFile(
    const std::string& name)
{
    File* file = getCurrentDirectory()->findFile(name);

    if (file == nullptr)
        throw std::runtime_error("File does not exist.");

    return file->getContent();
}

// حذف فایل

void FileSystem::removeFile(const std::string& name)
{
    Directory* current = getCurrentDirectory();

    std::vector<File>& files = current->getFiles();

    for (auto it = files.begin(); it != files.end(); ++it)
    {
        if (it->getName() == name)
        {
            files.erase(it);
            return;
        }
    }

    throw std::runtime_error("File does not exist.");
}


// اضافه کردن یک فایل به Staging

void FileSystem::gitAdd(
    const std::string& name,
    StagingArea& stagingArea,
    const std::vector<StagedFile>& lastSnapshot)
{
    if (name.empty())
    {
        throw std::invalid_argument("File name cannot be empty!");
    }

    std::string path = pwd();

    if (path != "/")
        path += "/";

    path += name;

    Directory* current = getCurrentDirectory();

    for (const File& file : current->getFiles())
    {
        if (file.getName() == name)
        {
            stagingArea.addFile(path, file);
            return;
        }
    }

    for (const StagedFile& oldFile : lastSnapshot)
    {
        if (oldFile.path == path)
        {
            stagingArea.markDeleted(path);
            return;
        }
    }

    throw std::runtime_error("File does not exist!");
}


// اضافه کردن تمام فایل‌های پوشه فعلی و زیرپوشه‌ها


void FileSystem::gitAddAll(
    StagingArea& stagingArea,
    const std::vector<StagedFile>& lastSnapshot)
{
    std::vector<StagedFile> currentFiles;

    auto collectFiles =
        [&](auto&& self,
            Directory* directory,
            const std::string& directoryPath) -> void
    {
        for (const File& file : directory->getFiles())
        {
            std::string path = directoryPath;

            if (path != "/")
                path += "/";

            path += file.getName();

            currentFiles.emplace_back(path, file);
        }

        for (Directory& subDirectory : directory->getDirectories())
        {
            std::string subPath = directoryPath;

            if (subPath != "/")
                subPath += "/";

            subPath += subDirectory.getName();

            self(self, &subDirectory, subPath);
        }
    };

    const std::string currentDirectoryPath = pwd();

    collectFiles(
        collectFiles,
        getCurrentDirectory(),
        currentDirectoryPath
    );

    std::string prefix = currentDirectoryPath;

    if (prefix != "/")
        prefix += "/";

    // مرحله اول: اضافه کردن فایل‌های موجود
    for (const StagedFile& current : currentFiles)
    {
        stagingArea.addFile(current.path, current.file);
    }

    // مرحله دوم: ثبت حذف فایل‌های قبلی
    for (const StagedFile& previous : lastSnapshot)
    {
        if (previous.path.find(prefix) != 0)
            continue;

        bool exists = false;

        for (const StagedFile& current : currentFiles)
        {
            if (current.path == previous.path)
            {
                exists = true;
                break;
            }
        }

        if (!exists)
        {
            stagingArea.markDeleted(previous.path);
        }
    }

    // مرحله سوم: حذف فایل‌های جدیدی که قبلاً Stage شده‌اند
    // اما دیگر در محیط کاری وجود ندارند
    std::vector<StagedFile> stagedFiles =
        stagingArea.getStagedFiles();

    for (const StagedFile& staged : stagedFiles)
    {
        if (staged.path.find(prefix) != 0)
            continue;

        bool existsInWorking = false;

        for (const StagedFile& current : currentFiles)
        {
            if (current.path == staged.path)
            {
                existsInWorking = true;
                break;
            }
        }

        bool existsInLastCommit = false;

        for (const StagedFile& previous : lastSnapshot)
        {
            if (previous.path == staged.path)
            {
                existsInLastCommit = true;
                break;
            }
        }

        if (!existsInWorking && !existsInLastCommit)
        {
            stagingArea.resetFile(staged.path);
        }
    }
}


// بازگرداندن یک فایل به وضعیت آخرین کامیت

void FileSystem::gitReset(
    const std::string& name,
    StagingArea& stagingArea,
    const std::vector<StagedFile>& lastSnapshot)
{
    if (!isValidName(name))
        throw std::runtime_error("Invalid file name.");

    std::string path = pwd();

    if (path != "/")
        path += "/";

    path += name;

    bool existsInStage = false;

    for (const StagedFile& staged : stagingArea.getStagedFiles())
    {
        if (staged.path == path)
        {
            existsInStage = true;
            break;
        }
    }

    bool existsInDeleted = stagingArea.isDeleted(path);

    bool existsInLastCommit = false;

    for (const StagedFile& previous : lastSnapshot)
    {
        if (previous.path == path)
        {
            existsInLastCommit = true;
            break;
        }
    }

    if (!existsInStage && !existsInDeleted && !existsInLastCommit)
        throw std::runtime_error("File is not staged.");

    stagingArea.resetFile(path);

    if (existsInLastCommit)
    {
        for (const StagedFile& previous : lastSnapshot)
        {
            if (previous.path == path)
            {
                stagingArea.addFile(previous.path, previous.file);
                break;
            }
        }
    }
}


std::vector<StagedFile> FileSystem::getAllFiles() const
{
    std::vector<StagedFile> result;

    auto collectFiles =
        [&](auto&& self,
            const Directory* directory,
            const std::string& directoryPath) -> void
    {
        for (const File& file : directory->getFiles())
        {
            std::string path = directoryPath;

            if (path != "/")
                path += "/";

            path += file.getName();

            result.emplace_back(path, file);
        }

        for (const Directory& subDirectory :
             directory->getDirectories())
        {
            std::string subPath = directoryPath;

            if (subPath != "/")
                subPath += "/";

            subPath += subDirectory.getName();

            self(self, &subDirectory, subPath);
        }
    };

    collectFiles(
        collectFiles,
        resolveDirectory(currentPath),
        pwd()
    );

    return result;
}
