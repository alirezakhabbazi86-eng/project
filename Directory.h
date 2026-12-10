
#ifndef DIRECTORY_H
#define DIRECTORY_H

#include <string>
#include <vector>
#include "File.h"

class Directory
{
private:
    std::string name;
    std::vector<File> files;
    std::vector<Directory> directories;

public:
    // سازنده پوشه
    Directory(const std::string& directoryName);

    // دریافت نام پوشه
    std::string getName() const;

    // دریافت فایل‌های پوشه
    const std::vector<File>& getFiles() const;
    std::vector<File>& getFiles();

    // دریافت زیرپوشه‌ها
const std::vector<Directory>& getDirectories() const;
std::vector<Directory>& getDirectories();
bool removeFile(const std::string& name);

    // اضافه کردن فایل و پوشه
    void addFile(const File& file);
    void addDirectory(const Directory& directory);

    // پیدا کردن فایل و پوشه
    File* findFile(const std::string& fileName);
    Directory* findDirectory(const std::string& directoryName);
    
};

#endif
