
#include "Repository.h"
#include <iostream>

Repository::Repository()
{
    initialized = false;
    nextCommitId = 1;
    currentBranch="";
}

void Repository::init()
{
    initialized = true;
}

bool Repository::isInitialized() const
{
    return initialized;
}

void Repository::addCommit(const Commit& commit)
{
    commits.push_back(commit);
}

int Repository::getCommitCount() const
{
    return commits.size();
}

int Repository::generateCommitId()
{
    return nextCommitId++;
}
Commit Repository::createCommit(int parentId,
                                const string& message,
                                const string& author,
                                const string& timestamp)
{
    int id = generateCommitId();

    Commit commit(id, parentId, -1,
                  message, author, timestamp);

    commits.push_back(commit);

    Branch* branch = getBranchByName(currentBranch);

    if (branch != nullptr)
    {
        branch->setCommitId(id);
    }

    return commit;
}
const Commit* Repository::getLastCommit() const
{
    if (commits.empty())
    {
        return nullptr;
    }

    return &commits.back();
}
Commit Repository::createCommit(const string& message,
                                const string& author,
                                const string& timestamp)
{
    if (currentBranch.empty())
    {
        cout << "No current branch selected!" << endl;
        return Commit(-1, -1, -1, "", "", "");
    }

    int parentId = -1;

    Branch* branch = getBranchByName(currentBranch);

    if (branch != nullptr)
    {
        parentId = branch->getCommitId();
    }

    return createCommit(parentId, message, author, timestamp);
}
void Repository::createBranch(const string& name)
{
    if (branchExists(name))
    {
        cout << "Branch already exists!" << endl;
        return;
    }

    const Commit* lastCommit = getLastCommit();

    int commitId = -1;

    if (lastCommit != nullptr)
    {
        commitId = lastCommit->getId();
    }

    Branch branch(name, commitId);

    branches.push_back(branch);
    if (currentBranch.empty())
{
    currentBranch = name;
}

    cout << "Branch created successfully!" << endl;
}
bool Repository::branchExists(const string& name) const
{
    for (const Branch& branch : branches)
    {
        if (branch.getName() == name)
        {
            return true;
        }
    }

    return false;
}
Branch* Repository::getBranchByName(const string& name)
{
    for (Branch& branch : branches)
    {
        if (branch.getName() == name)
        {
            return &branch;
        }
    }

    return nullptr;
}
void Repository::listBranches() const
{
    cout << "Branches:" << endl;

    for (const Branch& branch : branches)
    {
        cout << branch.getName()<< "    Commit ID: "<< branch.getCommitId() << endl;
    }
}
bool Repository::setCurrentBranch(const string& name)
{
    if (!branchExists(name))
    {
        return false;
    }

    currentBranch = name;

    return true;



}
string Repository::getCurrentBranch() const
{
    return currentBranch;
}
bool Repository::checkout(const string& branchName)
{
    if (!branchExists(branchName))
    {
        cout << "Branch does not exist!" << endl;
        return false;
    }
    if (currentBranch == branchName)
    {
    cout << "Already on branch '" << branchName << "'" << endl;
    return true;
    }

    currentBranch = branchName;

    cout << "Switched to branch '" << branchName << "'" << endl;

    return true;
}
bool Repository::deleteBranch(const string& name)
{
    if (!branchExists(name))
    {
        cout << "Branch does not exist!" << endl;
        return false;
    }

    if (currentBranch == name)
    {
        cout << "Cannot delete the current branch!" << endl;
        return false;
    }

    Branch* targetBranch = getBranchByName(name);
    Branch* current = getBranchByName(currentBranch);

    if (targetBranch == nullptr || current == nullptr)
    {
        return false;
    }

    int targetCommitId = targetBranch->getCommitId();
    int currentCommitId = current->getCommitId();

    if (!isAncestor(targetCommitId, currentCommitId))
    {
        cout << "Cannot delete branch: unmerged commits exist!" << endl;
        return false;
    }

    for (int i = 0; i < branches.size(); i++)
    {
        if (branches[i].getName() == name)
        {
            branches.erase(branches.begin() + i);

            cout << "Branch deleted successfully!" << endl;
            return true;
        }
    }

    return false;
}
bool Repository::isAncestor(int ancestorId, int commitId) const
{
    if (ancestorId == -1 || commitId == -1)
    {
        return false;
    }

    int tempId = commitId;

    while (tempId != -1)
    {
        if (tempId == ancestorId)
        {
            return true;
        }

        const Commit* commit = getCommitById(tempId);

        if (commit == nullptr)
        {
            return false;
        }

        tempId = commit->getParentId();
    }

    return false;
}
const Commit* Repository::getCommitById(int id) const
{
    for (const Commit& commit : commits)
    {
        if (commit.getId() == id)
        {
            return &commit;
        }
    }

    return nullptr;
}