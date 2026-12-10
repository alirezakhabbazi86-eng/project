
#include "Repository.h"
#include <algorithm>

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
    const string& message,
    const string& author,
    const string& timestamp)
{
    if (!initialized)
        throw runtime_error("Repository is not initialized!");

    // بررسی نام و ایمیل
    if (userConfig.getUserName().empty() ||
        userConfig.getUserEmail().empty())
    {
        throw runtime_error(
            "Please configure user.name and user.email first!"
        );
    }

    Branch* branch = getBranchByName(currentBranch);

    if (branch == nullptr)
        throw runtime_error("Current branch does not exist!");

    int parentId = branch->getCommitId();

    // بررسی تغییرات نسبت به آخرین Commit
    if (parentId != -1)
    {
        const Commit* parentCommit = getCommitById(parentId);

        if (parentCommit == nullptr)
            throw runtime_error("Parent commit does not exist!");

        const vector<StagedFile>& staged =
            stagingArea.getStagedFiles();

        const vector<StagedFile>& previous =
            parentCommit->getSnapshot();

        bool same = staged.size() == previous.size();

        if (same)
        {
            for (const StagedFile& oldFile : previous)
            {
                bool found = false;

                for (const StagedFile& newFile : staged)
                {
                    if (oldFile.path == newFile.path &&
                        oldFile.file == newFile.file)
                    {
                        found = true;
                        break;
                    }
                }

                if (!found)
                {
                    same = false;
                    break;
                }
            }
        }

        if (same && stagingArea.getDeletedPaths().empty())
            throw runtime_error("Nothing to commit!");
    }

    return createCommit(
        parentId,
        message,
        author,
        timestamp
    );
}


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

    // بررسی تغییرات نسبت به آخرین Commit
    if (parentId != -1)
    {
        const Commit* parentCommit = getCommitById(parentId);

        if (parentCommit != nullptr)
        {
            const vector<StagedFile>& staged =
                stagingArea.getStagedFiles();

            const vector<StagedFile>& previous =
                parentCommit->getSnapshot();

            bool same = staged.size() == previous.size();

            if (same)
            {
                for (size_t i = 0; i < staged.size(); ++i)
                {
                    if (!(staged[i] == previous[i]))
                    {
                        same = false;
                        break;
                    }
                }
            }

            if (same &&
                stagingArea.getDeletedPaths().empty())
            {
                throw runtime_error("Nothing to commit!");
            }
        }
    }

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


void Repository::status(const FileSystem& fileSystem) const
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }

    cout << "On branch " << currentBranch << endl;

    const Branch* branch = nullptr;

    for (const Branch& item : branches)
    {
        if (item.getName() == currentBranch)
        {
            branch = &item;
            break;
        }
    }

    if (branch == nullptr)
    {
        throw runtime_error("Current branch does not exist!");
    }

    const Commit* lastCommit = nullptr;

    if (branch->getCommitId() != -1)
    {
        lastCommit = getCommitById(branch->getCommitId());

        if (lastCommit == nullptr)
        {
            throw runtime_error("Last commit does not exist!");
        }
    }

    vector<StagedFile> previous;

    if (lastCommit != nullptr)
    {
        previous = lastCommit->getSnapshot();
    }

    const vector<StagedFile>& staged =
        stagingArea.getStagedFiles();

    vector<StagedFile> working =
        fileSystem.getAllFiles();

    vector<string> stagedChanges;
    vector<string> unstagedChanges;
    vector<string> untrackedFiles;

    // بررسی تغییرات آماده کامیت
    for (const StagedFile& file : staged)
    {
        bool found = false;

        for (const StagedFile& oldFile : previous)
        {
            if (file.path == oldFile.path)
            {
                found = true;

                if (!(file.file == oldFile.file))
                {
                    stagedChanges.push_back(
                        "modified: " + file.path
                    );
                }

                break;
            }
        }

        if (!found)
        {
            stagedChanges.push_back(
                "new file: " + file.path
            );
        }
    }

    // فایل‌های حذف‌شده آماده کامیت
    for (const string& path : stagingArea.getDeletedPaths())
    {
        stagedChanges.push_back(
            "deleted: " + path
        );
    }

    // بررسی تغییرات انجام‌شده ولی Stage نشده
    for (const StagedFile& file : staged)
    {
        bool found = false;

        for (const StagedFile& current : working)
        {
            if (file.path == current.path)
            {
                found = true;

                if (!(file.file == current.file))
                {
                    unstagedChanges.push_back(
                        "modified: " + file.path
                    );
                }

                break;
            }
        }

        if (!found)
        {
            unstagedChanges.push_back(
                "deleted: " + file.path
            );
        }
    }

    // بررسی فایل‌های ناشناخته
    for (const StagedFile& current : working)
    {
        bool found = false;

        for (const StagedFile& file : staged)
        {
            if (file.path == current.path)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            untrackedFiles.push_back(current.path);
        }
    }

    // مرتب‌سازی خروجی‌ها
    sort(stagedChanges.begin(), stagedChanges.end());
    sort(unstagedChanges.begin(), unstagedChanges.end());
    sort(untrackedFiles.begin(), untrackedFiles.end());

    // نمایش تغییرات آماده کامیت
    if (!stagedChanges.empty())
    {
        cout << "\nChanges to be committed:\n";

        for (const string& change : stagedChanges)
        {
            cout << "  " << change << endl;
        }
    }

    // نمایش تغییرات Stage نشده
    if (!unstagedChanges.empty())
    {
        cout << "\nChanges not staged for commit:\n";

        for (const string& change : unstagedChanges)
        {
            cout << "  " << change << endl;
        }
    }

    // نمایش فایل‌های ناشناخته
    if (!untrackedFiles.empty())
    {
        cout << "\nUntracked files:\n";

        for (const string& file : untrackedFiles)
        {
            cout << "  " << file << endl;
        }
    }

    // وضعیت پاک
    if (stagedChanges.empty() &&
        unstagedChanges.empty() &&
        untrackedFiles.empty())
    {
        cout << "nothing to commit, working tree clean" << endl;
    }
}


void Repository::log() const
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }

    const Branch* branch = nullptr;

    for (const Branch& item : branches)
    {
        if (item.getName() == currentBranch)
        {
            branch = &item;
            break;
        }
    }

    if (branch == nullptr)
    {
        throw runtime_error("Current branch does not exist!");
    }

    int currentCommitId = branch->getCommitId();

    if (currentCommitId == -1)
    {
        cout << "No commits yet." << endl;
        return;
    }

    vector<int> visited;
    vector<int> pending;

    pending.push_back(currentCommitId);

    while (!pending.empty())
    {
        int id = pending.back();
        pending.pop_back();

        if (find(visited.begin(), visited.end(), id)
            != visited.end())
        {
            continue;
        }

        const Commit* commit = getCommitById(id);

        if (commit == nullptr)
        {
            throw runtime_error("Commit not found!");
        }

        visited.push_back(id);

        cout << "--------------------------------" << endl;

        cout << "Commit: "
             << commit->getId() << endl;

        cout << "Parent: "
             << commit->getParentId() << endl;

        if (commit->getSecondParentId() != -1)
        {
            cout << "Second Parent: "
                 << commit->getSecondParentId() << endl;
        }

        cout << "Author: "
             << commit->getAuthor() << endl;

        cout << "Date: "
             << commit->getTimestamp() << endl;

        cout << "Message: "
             << commit->getMessage() << endl;

        // بررسی والد دوم
        if (commit->getSecondParentId() != -1)
        {
            pending.push_back(commit->getSecondParentId());
        }

        // بررسی والد اول
        if (commit->getParentId() != -1)
        {
            pending.push_back(commit->getParentId());
        }
    }

    cout << "--------------------------------" << endl;
}

