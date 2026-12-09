
#ifndef BRANCH_H
#define BRANCH_H

#include <string>

class Branch
{
private:
    std::string name;
    int commitId;

public:
    Branch(const std::string& name, int commitId);

    std::string getName() const;
    int getCommitId() const;

    void setCommitId(int commitId);
};

#endif
