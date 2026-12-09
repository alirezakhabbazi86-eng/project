
#include "FileSystem.h"
#include <stdexcept>
#include <algorithm>
#include <cctype>

// بررسی معتبر بودن نام فایل یا پوشه
bool isValidName(const std::string& name)
{
    if (name.empty() || name == "." || name == "..")
    {
        return false;
    }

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
    std::string result = "";

    for (const std::string& part : currentPath)
    {
        result += "/" + part;
    }

    if (result.empty())
    {
        return "/";
    }

    return result;
}

// تغییر مسیر
void FileSystem::changeDirectory(const std::string& path)
{
    if (path.empty())
    {
        throw std::runtime_error("Path cannot be empty.");
    }

    std::vector<std::string> newPath;

    if (path[0] == '/')
    {
        newPath.clear();
    }
    else
    {
        newPath = currentPath;
    }

    std::string part;

    for (size_t i = 0; i <= path.size(); i++)
    {
        if (i == path.size() || path[i] == '/')
        {
            if (part == "..")
            {
                if (!newPath.empty())
                {
                    newPath.pop_back();
                }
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
    {
        throw std::runtime_error("Directory does not exist.");
    }

    currentPath = newPath;
}

// ساخت پوشه
void FileSystem::createDirectory(const std::string& name)
{
    if (!isValidName(name))
    {
        throw std::runtime_error("Invalid directory name.");
    }

    Directory* current = getCurrentDirectory();

    current->addDirectory(Directory(name));
}

// نمایش فایل‌ها و پوشه‌ها
std::vector<std::string> FileSystem::list()
{
    Directory* current = getCurrentDirectory();

    std::vector<std::string> result;

    for (const File& file : current->getFiles())
    {
        result.push_back(file.getName());
    }

    for (const Directory& directory : current->getDirectories())
    {
        result.push_back(directory.getName() + "/");
    }

    std::sort(result.begin(), result.end());

    return result;
}

// ساخت فایل
void FileSystem::createFile(const std::string& name)
{
    if (!isValidName(name))
    {
        throw std::runtime_error("Invalid file name.");
    }

    Directory* current = getCurrentDirectory();

    if (current->findFile(name) != nullptr)
    {
        return;
    }

    current->addFile(File(name));
}

// جایگزین کردن محتوای فایل
void FileSystem::writeFile(
    const std::string& name,
    const std::string& content)
{
    if (!isValidName(name))
    {
        throw std::runtime_error("Invalid file name.");
    }

    Directory* current = getCurrentDirectory();

    File* file = current->findFile(name);

    if (file == nullptr)
    {
        createFile(name);
        file = current->findFile(name);
    }

    std::vector<std::string> newContent;
    newContent.push_back(content);

    file->setContent(newContent);
}

// اضافه کردن محتوا به انتهای فایل
void FileSystem::appendToFile(
    const std::string& name,
    const std::string& content)
{
    if (!isValidName(name))
    {
        throw std::runtime_error("Invalid file name.");
    }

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
    Directory* current = getCurrentDirectory();

    File* file = current->findFile(name);

    if (file == nullptr)
    {
        throw std::runtime_error("File does not exist.");
    }

    return file->getContent();
}

void FileSystem::removeFile(
    const std::string& name,
    StagingArea& stagingArea)
{
    Directory* current = getCurrentDirectory();

    std::vector<File>& files = current->getFiles();

    for (auto it = files.begin(); it != files.end(); ++it)
    {
        if (it->getName() == name)
        {
            std::string path = pwd() + "/" + name;

            // حذف فایل از محیط کاری
            files.erase(it);

            // ثبت حذف فایل در Staging
            stagingArea.removeFile(path);

            return;
        }
    }

    throw std::runtime_error("File does not exist.");
}

// اضافه کردن فایل به Staging Area
void FileSystem::gitAdd(
    const std::string& name,
    StagingArea& stagingArea)
{
    Directory* current = getCurrentDirectory();

    File* file = current->findFile(name);

    if (file == nullptr)
    {
        throw std::runtime_error("File does not exist.");
    }

    std::string path = pwd();

    if (path != "/")
    {
        path += "/";
    }

    path += name;

    stagingArea.addFile(path, *file);
}

// حذف فایل از Staging Area
void FileSystem::gitReset(
    const std::string& name,
    StagingArea& stagingArea)
{
    std::string path = pwd();

    if (path != "/")
    {
        path += "/";
    }

    path += name;

    stagingArea.removeFile(path);
}
