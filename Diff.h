
#ifndef DIFF_H
#define DIFF_H

#include <string>
#include <vector>

class Diff
{
public:
    static void compare(const std::vector<std::string>& oldLines,
                        const std::vector<std::string>& newLines);
};

#endif