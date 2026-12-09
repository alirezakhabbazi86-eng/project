
#include "Repository.h"

#include <iostream>
#include <stdexcept>
#include <algorithm>

// Constructor
Repository::Repository()
{
    initialized = false;
    nextCommitId = 1;
    currentBranch = "";
}

// Initialize Repository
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
    if (getCommitById(commit.getId()) != nullptr)
    {
        throw runtime_error("Commit ID already exists!");
    }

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

// Create Commit with parent ID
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

    if (parentId != -1 && getCommitById(parentId) == nullptr)
    {
        throw runtime_error("Parent commit does not exist!");
    }

    Branch* branch = getBranchByName(currentBranch);

    if (branch == nullptr)
    {
        throw runtime_error("Current branch does not exist!");
    }

    int id = generateCommitId();

    // Save the complete staged snapshot
    vector<StagedFile> snapshot =
        stagingArea.getStagedFiles();

    // Create Commit
    Commit commit(
        id,
        parentId,
        -1,
        message,
        author,
        timestamp,
        snapshot
    );

    // Store Commit
    commits.push_back(commit);

    // Update current branch
    branch->setCommitId(id);

    // Keep the committed snapshot in staging
    stagingArea.setFiles(snapshot);

    return commit;
}

// Create Commit using current branch's last commit
Commit Repository::createCommit(
    const string& message,
    const string& author,
    const string& timestamp)
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }
Branch* branch = getBranchByName(currentBranch);

if (branch == nullptr)
{
    throw runtime_error("Current branch does not exist!");
}

int parentId = branch->getCommitId();

if (parentId != -1)
{
    const Commit* parentCommit = getCommitById(parentId);

    if (parentCommit != nullptr &&
        stagingArea.getStagedFiles() == parentCommit->getSnapshot() &&
        stagingArea.getDeletedPaths().empty())
    {
        throw runtime_error("Nothing to commit!");
    }
}
    Branch* Branch = getBranchByName(currentBranch);

    if (branch == nullptr)
    {
        throw runtime_error("Current branch does not exist!");
    }

    int parentid = branch->getCommitId();

    return createCommit(
        parentId,
        message,
        author,
        timestamp
    );
}

// Get last created commit
const Commit* Repository::getLastCommit() const
{
    if (commits.empty())
    {
        return nullptr;
    }

    return &commits.back();
}

// Find Commit by ID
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

// Create Branch
void Repository::createBranch(const string& name)
{
    if (name.empty())
    {
        throw invalid_argument("Branch name cannot be empty!");
    }

    if (branchExists(name))
    {
        throw runtime_error("Branch already exists!");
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

// List Branches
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

// Set Current Branch
bool Repository::setCurrentBranch(const string& name)
{
    if (!branchExists(name))
    {
        return false;
    }

    currentBranch = name;

    return true;
}

// Get Current Branch
string Repository::getCurrentBranch() const
{
    return currentBranch;
}

// Checkout Branch
bool Repository::checkout(const string& branchName)
{
    if (branchName.empty())
    {
        cout << "Branch name cannot be empty!" << endl;
        return false;
    }

    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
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

    // Change current branch
    currentBranch = branchName;

    // Get the last commit of the selected branch
    int commitId = branch->getCommitId();

    const Commit* commit = getCommitById(commitId);

    if (commit != nullptr)
    {
        stagingArea.setFiles(commit->getSnapshot());
    }
    else
    {
        stagingArea.clear();
    }

    cout << "Switched to branch '"
         << branchName << "'" << endl;

    return true;
}

// Delete Branch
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

// Check Commit Ancestry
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

        if (find(
                visited.begin(),
                visited.end(),
                currentId) != visited.end())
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
