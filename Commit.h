
#ifndef COMMIT_H
#define COMMIT_H

#include <string>
#include <vector>
#include "StagingArea.h"

using namespace std;

class Commit
{
private:
    int id;
    int parentId;
    int secondParentId;

    string message;
    string author;
    string timestamp;

    // تصویر وضعیت فایل‌ها در زمان Commit
    vector<StagedFile> snapshot;

public:
    Commit(int id,
           int parentId,
           int secondParentId,
           const string& message,
           const string& author,
           const string& timestamp,
           const vector<StagedFile>& snapshot = {});

    int getId() const;
    int getParentId() const;
    int getSecondParentId() const;

    string getMessage() const;
    string getAuthor() const;
    string getTimestamp() const;

    const vector<StagedFile>& getSnapshot() const;
};

#endif
