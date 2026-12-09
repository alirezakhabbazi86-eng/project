
#include "Branch.h"

Branch::Branch(const std::string& name, int commitId)
    : name(name), commitId(commitId)
{
}

std::string Branch::getName() const
{
    return name;
}

int Branch::getCommitId() const
{
    return commitId;
}

void Branch::setCommitId(int commitId)
{
    this->commitId = commitId;
}
