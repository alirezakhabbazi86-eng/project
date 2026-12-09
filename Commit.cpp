
#include "Commit.h"

Commit::Commit(int id,
               int parentId,
               int secondParentId,
               const string& message,
               const string& author,
               const string& timestamp,
               const vector<StagedFile>& snapshot)
{
    this->id = id;
    this->parentId = parentId;
    this->secondParentId = secondParentId;

    this->message = message;
    this->author = author;
    this->timestamp = timestamp;

    this->snapshot = snapshot;
}

int Commit::getId() const
{
    return id;
}

int Commit::getParentId() const
{
    return parentId;
}

int Commit::getSecondParentId() const
{
    return secondParentId;
}

string Commit::getMessage() const
{
    return message;
}

string Commit::getAuthor() const
{
    return author;
}

string Commit::getTimestamp() const
{
    return timestamp;
}

const vector<StagedFile>& Commit::getSnapshot() const
{
    return snapshot;
}
