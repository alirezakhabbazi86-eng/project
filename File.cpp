
#include "File.h"

File::File(const std::string& fileName)
    : name(fileName)
{
}

std::string File::getName() const
{
    return name;
}

std::vector<std::string> File::getContent() const
{
    return content;
}

void File::setContent(const std::vector<std::string>& newContent)
{
    content = newContent;
}
