
#include "Repository.h"

#include <iostream>
#include <stdexcept>
#include <algorithm>

Repository::Repository()
{
    initialized = false;
    nextCommitId = 1;
    currentBranch = "";
}

void Repository::init()
{
    if (initialized)
    {
        throw runtime_error("Repository already initialized!");
    }

    initialized = true;

    createBranch("main");
}

bool Repository::isInitialized() const
{
    return initialized;
}

// Commit functions
void Repository::addCommit(const Commit& commit)
{
    commits.push_back(commit);

    if (commit.getId() >= nextCommitId)
    {
        nextCommitId = commit.getId() + 1;
    }
}

int Repository::getCommitCount() const
{
    return static_cast<int>(commits.size());
}

int Repository::generateCommitId()
{
    return nextCommitId++;
}

Commit Repository::createCommit(
    int parentId,
    const string& message,
    const string& author,
    const string& timestamp)
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }

    if (message.empty())
    {
        throw invalid_argument("Commit message cannot be empty!");
    }

    if (author.empty())
    {
        throw invalid_argument("Author cannot be empty!");
    }

    if (currentBranch.empty())
    {
        throw runtime_error("No current branch selected!");
    }

    int id = generateCommitId();

    // Save a complete copy of the staging area
    Commit commit(
        id,
        parentId,
        -1,
        message,
        author,
        timestamp,
        stagingArea.getStagedFiles()
    );

    commits.push_back(commit);

    Branch* branch = getBranchByName(currentBranch);

    if (branch != nullptr)
    {
        branch->setCommitId(id);
    }

    return commit;
}

Commit Repository::createCommit(
    int parentId,
    const string& message,
    const string& author,
    const string& timestamp)
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }

    if (message.empty())
    {
        throw invalid_argument("Commit message cannot be empty!");
    }

    if (author.empty())
    {
        throw invalid_argument("Author cannot be empty!");
    }

    if (currentBranch.empty())
    {
        throw runtime_error("No current branch selected!");
    }

    // ساخت شناسه Commit
    int id = generateCommitId();

    // گرفتن Snapshot کامل
    vector<StagedFile> snapshot =
        stagingArea.getStagedFiles();

    // ساخت Commit
    Commit commit(
        id,
        parentId,
        -1,
        message,
        author,
        timestamp,
        snapshot
    );

    // ذخیره Commit
    commits.push_back(commit);

    // به‌روزرسانی Branch
    Branch* branch = getBranchByName(currentBranch);

    if (branch != nullptr)
    {
        branch->setCommitId(id);
    }

    // حفظ Snapshot در Staging
    stagingArea.setFiles(snapshot);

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

const Commit* Repository::getCommitById(int id) const
{
    if (id < 0)
    {
        return nullptr;
    }

    for (const Commit& commit : commits)
    {
        if (commit.getId() == id)
        {
            return &commit;
        }
    }

    return nullptr;
}

// Branch functions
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

void Repository::createBranch(const string& name)
{
    if (name.empty())
    {
        cout << "Branch name cannot be empty!" << endl;
        return;
    }

    if (branchExists(name))
    {
        cout << "Branch already exists!" << endl;
        return;
    }

    int commitId = -1;

    Branch* current = getBranchByName(currentBranch);

    if (current != nullptr)
    {
        commitId = current->getCommitId();
    }

    Branch newBranch(name, commitId);

    branches.push_back(newBranch);

    if (currentBranch.empty())
    {
        currentBranch = name;
    }

    cout << "Branch created successfully!" << endl;
}

void Repository::listBranches() const
{
    cout << "Branches:" << endl;

    for (const Branch& branch : branches)
    {
        if (branch.getName() == currentBranch)
        {
            cout << "* ";
        }
        else
        {
            cout << "  ";
        }

        cout << branch.getName()
             << "    Commit ID: "
             << branch.getCommitId()
             << endl;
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
    if (branchName.empty())
    {
        cout << "Branch name cannot be empty!" << endl;
        return false;
    }

    Branch* branch = getBranchByName(branchName);

    if (branch == nullptr)
    {
        cout << "Branch does not exist!" << endl;
        return false;
    }

    if (currentBranch == branchName)
    {
        cout << "Already on branch '"
             << branchName << "'" << endl;
        return true;
    }

    // تغییر شاخه فعلی
    currentBranch = branchName;

    // پیدا کردن آخرین Commit شاخه
    int commitId = branch->getCommitId();

    const Commit* commit = getCommitById(commitId);

    if (commit != nullptr)
    {
        // بازیابی Snapshot در StagingArea
        stagingArea.setFiles(commit->getSnapshot());
    }
    else
    {
        // شاخه بدون Commit
        stagingArea.clear();
    }

    cout << "Switched to branch '"
         << branchName << "'" << endl;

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

    if (targetCommitId != -1 &&
        !isAncestor(targetCommitId, currentCommitId))
    {
        cout << "Cannot delete branch: "
             << "unmerged commits exist!" << endl;

        return false;
    }

    for (auto it = branches.begin();
         it != branches.end(); ++it)
    {
        if (it->getName() == name)
        {
            branches.erase(it);

            cout << "Branch deleted successfully!" << endl;
            return true;
        }
    }

    return false;
}

// Check commit ancestry
bool Repository::isAncestor(
    int ancestorId,
    int commitId) const
{
    if (ancestorId == -1 || commitId == -1)
    {
        return false;
    }

    if (ancestorId == commitId)
    {
        return true;
    }

    vector<int> visited;
    vector<int> pending;

    pending.push_back(commitId);

    while (!pending.empty())
    {
        int currentId = pending.back();
        pending.pop_back();

        if (find(visited.begin(), visited.end(), currentId)
            != visited.end())
        {
            continue;
        }

        visited.push_back(currentId);

        const Commit* commit = getCommitById(currentId);

        if (commit == nullptr)
        {
            continue;
        }

        int parent1 = commit->getParentId();
        int parent2 = commit->getSecondParentId();

        if (parent1 == ancestorId ||
            parent2 == ancestorId)
        {
            return true;
        }

        if (parent1 != -1)
        {
            pending.push_back(parent1);
        }

        if (parent2 != -1)
        {
            pending.push_back(parent2);
        }
    }

    return false;
}

// UserConfig functions
UserConfig& Repository::getUserConfig()
{
    return userConfig;
}

const UserConfig& Repository::getUserConfig() const
{
    return userConfig;
}

// StagingArea functions
StagingArea& Repository::getStagingArea()
{
    return stagingArea;
}

const StagingArea& Repository::getStagingArea() const
{
    return stagingArea;
}
