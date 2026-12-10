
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
        {
            return false;
        }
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

// پیدا کردن پوشه به صورت const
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
            return nullptr;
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

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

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

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

    if (current->findFile(name) != nullptr)
        throw std::runtime_error("File already exists.");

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

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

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

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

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
    Directory* current = getCurrentDirectory();

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

    File* file = current->findFile(name);

    if (file == nullptr)
        throw std::runtime_error("File does not exist.");

    return file->getContent();
}

// حذف فایل
void FileSystem::removeFile(const std::string& name)
{
    Directory* current = getCurrentDirectory();

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

    if (!current->removeFile(name))
        throw std::runtime_error("File does not exist!");
}

// اضافه کردن یک فایل به Staging
void FileSystem::gitAdd(
    const std::string& name,
    StagingArea& stagingArea,
    const std::vector<StagedFile>& lastSnapshot)
{
    if (name.empty())
        throw std::invalid_argument("File name cannot be empty!");

    std::string path = pwd();

    if (path != "/")
        path += "/";

    path += name;

    Directory* current = getCurrentDirectory();

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist.");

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

// دریافت فایل‌های پوشه فعلی و زیرپوشه‌ها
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

    const Directory* current = resolveDirectory(currentPath);

    if (current == nullptr)
        throw std::runtime_error("Current directory does not exist!");

    collectFiles(collectFiles, current, pwd());

    return result;
}

// دریافت تمام فایل‌های موجود در کل مخزن از ریشه
std::vector<StagedFile> FileSystem::getAllFilesFromRoot() const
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

    collectFiles(collectFiles, &root, "/");

    return result;
}

// بازگرداندن فایل از Staging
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

// اضافه کردن تمام فایل‌ها به Staging
void FileSystem::gitAddAll(
    StagingArea& stagingArea,
    const std::vector<StagedFile>& lastSnapshot)
{
    // دریافت تمام فایل‌های مخزن، نه فقط پوشه فعلی
    std::vector<StagedFile> currentFiles = getAllFilesFromRoot();

    // اضافه کردن و به‌روزرسانی فایل‌های موجود
    for (const StagedFile& file : currentFiles)
    {
        stagingArea.addFile(file.path, file.file);
    }

    // شناسایی فایل‌های حذف‌شده
    for (const StagedFile& oldFile : lastSnapshot)
    {
        bool exists = false;

        for (const StagedFile& currentFile : currentFiles)
        {
            if (currentFile.path == oldFile.path)
            {
                exists = true;
                break;
            }
        }

        if (!exists)
            stagingArea.markDeleted(oldFile.path);
    }
}

// بازگرداندن فایل‌های پوشه کاری مطابق Snapshot کامیت مقصد
void FileSystem::restoreSnapshot(
    const std::vector<StagedFile>& previousSnapshot,
    const std::vector<StagedFile>& targetSnapshot)
{
    // استخراج مسیر پوشه‌ها و نام فایل
    auto parsePath = [](
        const std::string& path,
        std::string& fileName)
    {
        std::vector<std::string> parts;
        std::string part;

        for (char ch : path)
        {
            if (ch == '/')
            {
                if (!part.empty())
                {
                    parts.push_back(part);
                    part.clear();
                }
            }
            else
            {
                part += ch;
            }
        }

        if (!part.empty())
            parts.push_back(part);

        if (parts.empty())
            throw std::runtime_error("Invalid snapshot file path.");

        fileName = parts.back();
        parts.pop_back();

        return parts;
    };

    // حذف فایل‌های Snapshot قبلی
    for (const StagedFile& oldFile : previousSnapshot)
    {
        std::string fileName;

        std::vector<std::string> directories =
            parsePath(oldFile.path, fileName);

        Directory* parent = resolveDirectory(directories);

        if (parent == nullptr)
            continue;

        std::vector<File>& files = parent->getFiles();

        for (auto it = files.begin(); it != files.end(); ++it)
        {
            if (it->getName() == fileName)
            {
                files.erase(it);
                break;
            }
        }
    }

    // شناسایی مسیر پوشه‌های Snapshot قبلی
    std::vector<std::vector<std::string>> oldDirectories;

    for (const StagedFile& oldFile : previousSnapshot)
    {
        std::string fileName;

        std::vector<std::string> directories =
            parsePath(oldFile.path, fileName);

        for (size_t i = 1; i <= directories.size(); ++i)
        {
            std::vector<std::string> currentPath(
                directories.begin(),
                directories.begin() + i
            );

            oldDirectories.push_back(currentPath);
        }
    }

    // حذف مسیرهای تکراری
    std::sort(oldDirectories.begin(), oldDirectories.end());

    oldDirectories.erase(
        std::unique(oldDirectories.begin(), oldDirectories.end()),
        oldDirectories.end()
    );

    // ابتدا پوشه‌های عمیق‌تر بررسی شوند
    std::sort(
        oldDirectories.begin(),
        oldDirectories.end(),
        [](const std::vector<std::string>& a,
           const std::vector<std::string>& b)
        {
            return a.size() > b.size();
        }
    );

    // حذف پوشه‌های اضافی در صورت خالی بودن
    for (const std::vector<std::string>& directoryPath :
         oldDirectories)
    {
        std::string fullPath;

        for (const std::string& part : directoryPath)
            fullPath += "/" + part;

        bool needed = false;

        for (const StagedFile& targetFile : targetSnapshot)
        {
            if (targetFile.path.compare(
                    0, fullPath.size(), fullPath) == 0 &&
                targetFile.path.size() > fullPath.size() &&
                targetFile.path[fullPath.size()] == '/')
            {
                needed = true;
                break;
            }
        }

        if (needed)
            continue;

        std::vector<std::string> parentPath(
            directoryPath.begin(),
            directoryPath.end() - 1
        );

        Directory* parent = resolveDirectory(parentPath);

        if (parent == nullptr)
            continue;

        std::vector<Directory>& subDirectories =
            parent->getDirectories();

        for (auto it = subDirectories.begin();
             it != subDirectories.end(); ++it)
        {
            if (it->getName() == directoryPath.back())
            {
                if (it->getFiles().empty() &&
                    it->getDirectories().empty())
                {
                    subDirectories.erase(it);
                }

                break;
            }
        }
    }

    // بازگرداندن فایل‌های Snapshot مقصد
    for (const StagedFile& targetFile : targetSnapshot)
    {
        std::string fileName;

        std::vector<std::string> directories =
            parsePath(targetFile.path, fileName);

        Directory* parent = &root;

        // ساخت پوشه‌های موردنیاز
        for (const std::string& directoryName : directories)
        {
            Directory* next =
                parent->findDirectory(directoryName);

            if (next == nullptr)
            {
                parent->addDirectory(Directory(directoryName));
                next = parent->findDirectory(directoryName);
            }

            parent = next;
        }

        File* existingFile = parent->findFile(fileName);

        if (existingFile != nullptr)
        {
            existingFile->setContent(
                targetFile.file.getContent()
            );
        }
        else
        {
            parent->addFile(targetFile.file);
        }
    }
}
