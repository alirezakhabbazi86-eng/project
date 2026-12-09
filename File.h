
#ifndef FILE_H
#define FILE_H

#include <string>
#include <vector>

class File
{
private:
    std::string name;
    std::vector<std::string> content;
    bool operator==(const File& other) const;
public:
    File(const std::string& fileName);

    std::string getName() const;
    std::vector<std::string> getContent() const;

    void setContent(const std::vector<std::string>& newContent);

    bool operator==(const File& other) const;
};

#endif
