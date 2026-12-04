
#include "FileSystem.h"
#include <algorithm>
#include <sstream>
#include <stdexcept>

// سازنده کلاس و ایجاد پوشه اصلی
FileSystem::FileSystem()
    : root("/"), currentPath()
{
}

// پیدا کردن پوشه بر اساس مسیر
Directory* FileSystem::resolveDirectory(
    const std::vector<std::string>& path)
{
    Directory* current = &root;

    // حرکت در مسیر و پیدا کردن پوشه‌ها
    for (const std::string& part : path)
    {
        current = current->findDirectory(part);

        // اگر پوشه پیدا نشد، خطا ایجاد می‌شود
        if (current == nullptr)
        {
            throw std::runtime_error("Directory not found.");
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
    std::string path = "";

    for (const std::string& part : currentPath)
    {
        path += "/" + part;
    }

    if (path.empty())
    {
        return "/";
    }

    return path;
}
