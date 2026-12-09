
#ifndef STAGINGAREA_H
#define STAGINGAREA_H

#include <string>
#include <vector>
#include "File.h"

struct StagedFile
{
    std::string path;
    File file;

    StagedFile(const std::string& filePath,
               const File& sourceFile);

    bool operator==(const StagedFile& other) const;
};

class StagingArea
{
private:
    std::vector<StagedFile> stagedFiles;
    std::vector<std::string> deletedPaths;

public:
    void addFile(const std::string& path,
                 const File& file);

    void removeFile(const std::string& path);

    void markDeleted(const std::string& path);

    bool isDeleted(const std::string& path) const;

    const std::vector<StagedFile>& getStagedFiles() const;

    const std::vector<std::string>& getDeletedPaths() const;

    void setFiles(const std::vector<StagedFile>& files);

    void clear();

    void resetFile(const std::string& path);
};

#endif
