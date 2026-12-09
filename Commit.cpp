
#include "Commit.h"

Commit::Commit(int id,
               int parentId,
               int secondParentId,
               const std::string& message,
               const std::string& author,
               const std::string& timestamp,
               const std::vector<StagedFile>& snapshot)
    : id(id),
      parentId(parentId),
      secondParentId(secondParentId),
      message(message),
      author(author),
      timestamp(timestamp),
      snapshot(snapshot)
{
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

std::string Commit::getMessage() const
{
    return message;
}

std::string Commit::getAuthor() const
{
    return author;
}

std::string Commit::getTimestamp() const
{
    return timestamp;
}

const std::vector<StagedFile>& Commit::getSnapshot() const
{
    return snapshot;
}
