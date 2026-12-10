
#include "Directory.h"
#include <stdexcept>

Directory::Directory(const std::string& directoryName)
    : name(directoryName)
{
}

std::string Directory::getName() const
{
    return name;
}

const std::vector<File>& Directory::getFiles() const
{
    return files;
}

const std::vector<Directory>& Directory::getDirectories() const
{
    return directories;
}

void Directory::addFile(const File& file)
{
    if (findFile(file.getName()) != nullptr ||
        findDirectory(file.getName()) != nullptr)
    {
        throw std::runtime_error("A file or directory with this name already exists.");
    }

    files.push_back(file);
}

void Directory::addDirectory(const Directory& directory)
{
    if (findFile(directory.getName()) != nullptr ||
        findDirectory(directory.getName()) != nullptr)
    {
        throw std::runtime_error("A file or directory with this name already exists.");
    }

    directories.push_back(directory);
}

File* Directory::findFile(const std::string& fileName)
{
    for (File& file : files)
    {
        if (file.getName() == fileName)
        {
            return &file;
        }
    }

    return nullptr;
}

Directory* Directory::findDirectory(const std::string& directoryName)
{
    for (Directory& directory : directories)
    {
        if (directory.getName() == directoryName)
        {
            return &directory;
        }
    }

    return nullptr;
}
// دریافت فایل‌ها با امکان تغییر
std::vector<File>& Directory::getFiles()
{
    return files;
}
// دریافت زیرپوشه‌ها با امکان تغییر
std::vector<Directory>& Directory::getDirectories()
{
    return directories;
}
bool Directory::removeFile(const std::string& name)
{
    for (auto it = files.begin(); it != files.end(); ++it)
    {
        if (it->getName() == name)
        {
            files.erase(it);
            return true;
        }
    }

    return false;
}