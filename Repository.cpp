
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
    detachedHead = false;
detachedCommitId = -1;
mergeInProgress = false;
mergeTargetCommitId = -1;
mergeMessage = "";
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
    if (mergeInProgress)
{
    throw runtime_error(
        "Cannot create a normal commit while a merge is in progress.");
}

    if (message.empty())
    {
        throw runtime_error("Commit message cannot be empty!");
    }

    if (parentId != -1 &&
        getCommitById(parentId) == nullptr)
    {
        throw runtime_error("Parent commit does not exist!");
    }

    // بررسی Branch یا Detached HEAD
    Branch* branch = nullptr;

    if (!detachedHead)
    {
        branch = getBranchByName(currentBranch);

        if (branch == nullptr)
        {
            throw runtime_error("Current branch does not exist!");
        }
    }
    else if (parentId != detachedCommitId)
    {
        throw runtime_error(
            "Parent commit does not match detached HEAD!");
    }

    // دریافت Snapshot کامیت والد
    vector<StagedFile> previousSnapshot;

    if (parentId != -1)
    {
        previousSnapshot =
            getCommitById(parentId)->getSnapshot();
    }

    // شروع Snapshot جدید با فایل‌های کامیت قبلی
    vector<StagedFile> snapshot = previousSnapshot;

    // اعمال فایل‌های اضافه‌شده یا تغییرکرده
    for (const StagedFile& stagedFile :
         stagingArea.getStagedFiles())
    {
        bool found = false;

        for (StagedFile& currentFile : snapshot)
        {
            if (currentFile.path == stagedFile.path)
            {
                currentFile = stagedFile;
                found = true;
                break;
            }
        }

        if (!found)
        {
            snapshot.push_back(stagedFile);
        }
    }

    // حذف فایل‌های علامت‌گذاری‌شده برای حذف
    for (const string& deletedPath :
         stagingArea.getDeletedPaths())
    {
        for (auto it = snapshot.begin();
             it != snapshot.end();)
        {
            if (it->path == deletedPath)
            {
                it = snapshot.erase(it);
            }
            else
            {
                ++it;
            }
        }
    }

    // بررسی وجود تغییر واقعی
    bool hasChanges = false;

    if (snapshot.size() != previousSnapshot.size())
    {
        hasChanges = true;
    }
    else
    {
        for (const StagedFile& current : snapshot)
        {
            bool found = false;

            for (const StagedFile& previous : previousSnapshot)
            {
                if (current.path == previous.path)
                {
                    found = true;

                    if (!(current.file == previous.file))
                    {
                        hasChanges = true;
                    }

                    break;
                }
            }

            if (!found)
            {
                hasChanges = true;
            }

            if (hasChanges)
            {
                break;
            }
        }
    }

    if (!hasChanges)
    {
        throw runtime_error("Nothing to commit!");
    }

    // بررسی تنظیمات کاربر
    string userName = userConfig.getUserName();
    string userEmail = userConfig.getUserEmail();

    if (userName.empty() || userEmail.empty())
    {
        throw runtime_error(
            "Please configure user.name and user.email first!");
    }

    string commitAuthor =
        userName + " <" + userEmail + ">";

    // تولید شناسه کامیت
    int id = generateCommitId();

    // ساخت کامیت جدید
    Commit commit(
        id,
        parentId,
        -1,
        message,
        commitAuthor,
        timestamp,
        snapshot
    );

    commits.push_back(commit);

    // به‌روزرسانی HEAD
    if (detachedHead)
    {
        detachedCommitId = id;
    }
    else
    {
        branch->setCommitId(id);
    }

    // پاک‌سازی تغییرات Staging
    stagingArea.setFiles(snapshot);

    return commit;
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

    if (message.empty())
    {
        throw runtime_error("Commit message cannot be empty!");
    }

    int parentId = getCurrentCommitId();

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

    // دریافت Commit فعلی HEAD
    int commitId = getCurrentCommitId();

    // ایجاد Branch جدید از Commit فعلی
    Branch newBranch(name, commitId);

    branches.push_back(newBranch);

    // اگر هیچ Branch فعالی وجود ندارد
    if (!detachedHead && currentBranch.empty())
    {
        currentBranch = name;
    }
}



// List Branches

void Repository::listBranches() const
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }

    // نمایش وضعیت Detached HEAD
    if (detachedHead)
    {
        cout << "HEAD detached at "
             << detachedCommitId << endl;
    }

    // نمایش Branchها
    for (const Branch& branch : branches)
    {
        if (!detachedHead &&
            branch.getName() == currentBranch)
        {
            cout << "* ";
        }
        else
        {
            cout << "  ";
        }

        cout << branch.getName()
             << " Commit ID - "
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

    // خروج از حالت Detached HEAD
    detachedHead = false;
    detachedCommitId = -1;

    // دریافت Branch
    Branch* branch = getBranchByName(name);

    if (branch == nullptr)
    {
        return false;
    }

    // بارگذاری Snapshot مربوط به Branch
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

    return true;
}


// Get Current Branch
string Repository::getCurrentBranch() const
{
    return currentBranch;
}
bool Repository::isDetachedHead() const
{
    return detachedHead;
}

int Repository::getCurrentCommitId() const
{
    if (detachedHead)
    {
        return detachedCommitId;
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
        return -1;
    }

    return branch->getCommitId();
}
// Checkout Branch

bool Repository::checkout(const string& branchName)
{
    if (!initialized)
    {
        throw runtime_error("Repository is not initialized!");
    }
      if (mergeInProgress)
{
    throw runtime_error(
        "Cannot checkout while a merge is in progress.");
}
    if (branchName.empty())
    {
        throw runtime_error("Checkout target cannot be empty!");
    }

    // بررسی مقصد به عنوان Branch
    Branch* branch = getBranchByName(branchName);

    if (branch != nullptr)
    {
        if (!detachedHead && currentBranch == branchName)
        {
            return true;
        }

        currentBranch = branchName;
        detachedHead = false;
        detachedCommitId = -1;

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

        return true;
    }

    // بررسی مقصد به عنوان Commit ID
    try
    {
        size_t position = 0;

        int commitId = stoi(branchName, &position);

        if (position != branchName.size())
        {
            return false;
        }

        const Commit* commit = getCommitById(commitId);

        if (commit == nullptr)
        {
            return false;
        }

        // ورود به حالت Detached HEAD
        detachedHead = true;
        detachedCommitId = commitId;
        currentBranch = "";

        stagingArea.setFiles(commit->getSnapshot());

        return true;
    }
    catch (const exception&)
    {
        return false;
    }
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
bool Repository::isAncestor(int ancestorId, int commitId) const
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

    // نمایش وضعیت HEAD
    if (detachedHead)
    {
        cout << "HEAD detached at "
             << detachedCommitId << endl;
    }
    else
    {
        cout << "On branch " << currentBranch << endl;
    }

    // دریافت شناسه کامیت جاری
    int currentCommitId = getCurrentCommitId();

    const Commit* lastCommit = nullptr;

    if (currentCommitId != -1)
    {
        lastCommit = getCommitById(currentCommitId);

        if (lastCommit == nullptr)
        {
            throw runtime_error("Last commit does not exist!");
        }
    }

    // دریافت Snapshot کامیت قبلی
    vector<StagedFile> previous;

    if (lastCommit != nullptr)
    {
        previous = lastCommit->getSnapshot();
    }

    // دریافت فایل‌های Stage شده
    const vector<StagedFile>& staged =
        stagingArea.getStagedFiles();

   // دریافت تمام فایل‌های موجود در کل مخزن
vector<StagedFile> working =
    fileSystem.getAllFilesFromRoot();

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

    // بررسی تغییرات Stage نشده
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

    // مرتب‌سازی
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

    // نمایش وضعیت HEAD
    if (detachedHead)
    {
        cout << "HEAD detached at "
             << detachedCommitId << endl;
    }
    else
    {
        cout << "On branch "
             << currentBranch << endl;
    }

    // دریافت شناسه کامیت جاری
    int currentCommitId = getCurrentCommitId();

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
            pending.push_back(
                commit->getSecondParentId()
            );
        }

        // بررسی والد اول
        if (commit->getParentId() != -1)
        {
            pending.push_back(
                commit->getParentId()
            );
        }
    }

    cout << "--------------------------------" << endl;
}

bool Repository::fastForwardMerge(
    const string& branchName,
    FileSystem& fileSystem)
{
    if (!initialized)
        throw runtime_error("Repository is not initialized.");
if (mergeInProgress)
{
    throw runtime_error(
        "Another merge is already in progress.");
}


    if (detachedHead)
        throw runtime_error("Cannot merge while HEAD is detached.");

    Branch* targetBranch = getBranchByName(branchName);

    if (targetBranch == nullptr)
        throw runtime_error("Branch does not exist.");

    if (branchName == currentBranch)
        throw runtime_error("Cannot merge the current branch into itself.");

    int currentCommitId = getCurrentCommitId();
    int targetCommitId = targetBranch->getCommitId();

    if (targetCommitId == -1)
        throw runtime_error("Target branch has no commits.");
    if (currentCommitId == -1)
{
    throw runtime_error(
        "Current branch has no commits.");
}
    if (currentCommitId == targetCommitId)
        return true;
     

    if (!isAncestor(currentCommitId, targetCommitId))
        return false;

    const Commit* currentCommit =
        getCommitById(currentCommitId);

    const Commit* targetCommit =
        getCommitById(targetCommitId);

    if (targetCommit == nullptr)
        throw runtime_error("Target commit does not exist.");

    // گرفتن Snapshot کامیت فعلی
    vector<StagedFile> currentSnapshot;

    if (currentCommit != nullptr)
        currentSnapshot = currentCommit->getSnapshot();

    // دریافت فایل‌های فعلی Workspace
    vector<StagedFile> workingFiles =
        fileSystem.getAllFilesFromRoot();

    // دریافت فایل‌های Staging Area
    vector<StagedFile> stagedFiles =
        stagingArea.getStagedFiles();

    // مقایسه دو Snapshot
    

    // بررسی تغییرات ثبت‌نشده Workspace
    if (!sameSnapshot(currentSnapshot, workingFiles))
    {
        throw runtime_error(
            "You have uncommitted changes in working directory."
        );
    }

    // بررسی تغییرات Staging Area
    if (!sameSnapshot(currentSnapshot, stagedFiles) ||
        !stagingArea.getDeletedPaths().empty())
    {
        throw runtime_error(
            "You have staged changes. Commit or reset them first."
        );
    }

   // بررسی وجود شاخه فعلی قبل از تغییر Workspace
Branch* current = getBranchByName(currentBranch);

if (current == nullptr)
{
    throw runtime_error("Current branch does not exist.");
}

// به‌روزرسانی Workspace
fileSystem.restoreSnapshot(
    currentSnapshot,
    targetCommit->getSnapshot()
);

// به‌روزرسانی Staging Area
stagingArea.setFiles(targetCommit->getSnapshot());

// انتقال شاخه فعلی به Commit مقصد
current->setCommitId(targetCommitId);

return true;

}
void Repository::collectAncestors(
    int startId,
    vector<int>& ancestors) const
{
    if (getCommitById(startId) == nullptr)
    {
        return;
    }

    vector<int> pending;
    pending.push_back(startId);

    while (!pending.empty())
    {
        int currentId = pending.back();
        pending.pop_back();

        bool alreadyVisited = false;

        for (int id : ancestors)
        {
            if (id == currentId)
            {
                alreadyVisited = true;
                break;
            }
        }

        if (alreadyVisited)
        {
            continue;
        }

        ancestors.push_back(currentId);

        const Commit* commit = getCommitById(currentId);

        if (commit == nullptr)
        {
            continue;
        }

        int parent1 = commit->getParentId();
        int parent2 = commit->getSecondParentId();

        if (parent1 != -1)
        {
            pending.push_back(parent1);
        }

        if (parent2 != -1)
        {
            pending.push_back(parent2);
        }
    }
}
int Repository::getAncestorDistance(
    int startId,
    int targetId) const
{
    if (getCommitById(startId) == nullptr ||
        getCommitById(targetId) == nullptr)
    {
        return -1;
    }

    vector<int> pendingIds;
    vector<int> pendingDistances;
    vector<int> visited;

    pendingIds.push_back(startId);
    pendingDistances.push_back(0);

    int index = 0;

    while (index < pendingIds.size())
    {
        int currentId = pendingIds[index];
        int currentDistance = pendingDistances[index];

        index++;

        if (currentId == targetId)
        {
            return currentDistance;
        }

        bool alreadyVisited = false;

        for (int id : visited)
        {
            if (id == currentId)
            {
                alreadyVisited = true;
                break;
            }
        }

        if (alreadyVisited)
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

        if (parent1 != -1)
        {
            pendingIds.push_back(parent1);
            pendingDistances.push_back(currentDistance + 1);
        }

        if (parent2 != -1)
        {
            pendingIds.push_back(parent2);
            pendingDistances.push_back(currentDistance + 1);
        }
    }

    return -1;
}
int Repository::findMergeBase(
    int firstCommitId,
    int secondCommitId) const
{
    if (getCommitById(firstCommitId) == nullptr ||
        getCommitById(secondCommitId) == nullptr)
    {
        return -1;
    }

    vector<int> firstAncestors;

    collectAncestors(
        firstCommitId,
        firstAncestors
    );

    int bestCommitId = -1;
    int bestTotalDistance = -1;
    int bestMaxDistance = -1;

    for (int candidateId : firstAncestors)
    {
        if (!isAncestor(candidateId, secondCommitId))
        {
            continue;
        }

        int firstDistance = getAncestorDistance(
            firstCommitId,
            candidateId
        );

        int secondDistance = getAncestorDistance(
            secondCommitId,
            candidateId
        );

        if (firstDistance == -1 ||
            secondDistance == -1)
        {
            continue;
        }

        int totalDistance =
            firstDistance + secondDistance;

        int maxDistance = firstDistance;

        if (secondDistance > maxDistance)
        {
            maxDistance = secondDistance;
        }

        if (bestCommitId == -1 ||
            totalDistance < bestTotalDistance ||
            (totalDistance == bestTotalDistance &&
             maxDistance < bestMaxDistance))
        {
            bestCommitId = candidateId;
            bestTotalDistance = totalDistance;
            bestMaxDistance = maxDistance;
        }
    }

    return bestCommitId;
}
Commit Repository::createMergeCommit(
    int parentId,
    int secondParentId,
    const string& message,
    const string& author,
    const string& timestamp,
    const vector<StagedFile>& snapshot)
{
    if (!initialized)
    {
        throw runtime_error(
            "Repository is not initialized!");
    }

    if (message.empty())
    {
        throw runtime_error(
            "Commit message cannot be empty!");
    }

    if (parentId == -1 ||
        secondParentId == -1)
    {
        throw runtime_error(
            "Merge commit must have two parents!");
    }

    if (getCommitById(parentId) == nullptr ||
        getCommitById(secondParentId) == nullptr)
    {
        throw runtime_error(
            "Parent commit does not exist!");
    }

    if (detachedHead)
    {
        throw runtime_error(
            "Cannot create merge commit in detached HEAD!");
    }

    Branch* branch = getBranchByName(currentBranch);

    if (branch == nullptr)
    {
        throw runtime_error(
            "Current branch does not exist!");
    }

    string userName = userConfig.getUserName();
    string userEmail = userConfig.getUserEmail();

    if (userName.empty() || userEmail.empty())
    {
        throw runtime_error(
            "Please configure user.name and user.email first!");
    }

    string commitAuthor =
        userName + " <" + userEmail + ">";

    int id = generateCommitId();

    Commit commit(
        id,
        parentId,
        secondParentId,
        message,
        commitAuthor,
        timestamp,
        snapshot
    );

    commits.push_back(commit);

    branch->setCommitId(id);

    stagingArea.setFiles(snapshot);

    return commit;
}
const StagedFile* Repository::findFileInSnapshot(
    const vector<StagedFile>& snapshot,
    const string& path) const
{
    for (const StagedFile& file : snapshot)
    {
        if (file.path == path)
        {
            return &file;
        }
    }

    return nullptr;
}
bool Repository::buildMergedSnapshot(
    const vector<StagedFile>& baseSnapshot,
    const vector<StagedFile>& currentSnapshot,
    const vector<StagedFile>& targetSnapshot,
    vector<StagedFile>& mergedSnapshot,
    vector<string>& conflictPaths
) const
{ mergedSnapshot.clear();
conflictPaths.clear();
    mergedSnapshot.clear();

    vector<string> allPaths;

    // جمع‌آوری مسیرهای موجود در Base
    for (const StagedFile& file : baseSnapshot)
    {
        allPaths.push_back(file.path);
    }

    // جمع‌آوری مسیرهای موجود در Current
    for (const StagedFile& file : currentSnapshot)
    {
        bool found = false;

        for (const string& path : allPaths)
        {
            if (path == file.path)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            allPaths.push_back(file.path);
        }
    }

    // جمع‌آوری مسیرهای موجود در Target
    for (const StagedFile& file : targetSnapshot)
    {
        bool found = false;

        for (const string& path : allPaths)
        {
            if (path == file.path)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            allPaths.push_back(file.path);
        }
    }

    // مقایسه سه نسخه هر فایل
    for (const string& path : allPaths)
    {
        const StagedFile* baseFile =
            findFileInSnapshot(baseSnapshot, path);

        const StagedFile* currentFile =
            findFileInSnapshot(currentSnapshot, path);

        const StagedFile* targetFile =
            findFileInSnapshot(targetSnapshot, path);

        bool currentChanged = false;
        bool targetChanged = false;

        // آیا Current نسبت به Base تغییر کرده؟
        if (baseFile == nullptr)
        {
            currentChanged = (currentFile != nullptr);
        }
        else if (currentFile == nullptr)
        {
            currentChanged = true;
        }
        else
        {
            currentChanged =
                !(baseFile->file == currentFile->file);
        }

        // آیا Target نسبت به Base تغییر کرده؟
        if (baseFile == nullptr)
        {
            targetChanged = (targetFile != nullptr);
        }
        else if (targetFile == nullptr)
        {
            targetChanged = true;
        }
        else
        {
            targetChanged =!(baseFile->file == targetFile->file);
        }

        // هر دو شاخه بدون تغییر
        if (!currentChanged && !targetChanged)
        {
            if (baseFile != nullptr)
            {
                mergedSnapshot.push_back(*baseFile);
            }
        }

        // فقط Current تغییر کرده
        else if (currentChanged && !targetChanged)
        {
            if (currentFile != nullptr)
            {
                mergedSnapshot.push_back(*currentFile);
            }
        }

        // فقط Target تغییر کرده
        else if (!currentChanged && targetChanged)
        {
            if (targetFile != nullptr)
            {
                mergedSnapshot.push_back(*targetFile);
            }
        }

        // هر دو شاخه تغییر یکسان دارند
        else if (currentFile == nullptr &&
                 targetFile == nullptr)
        {
            // فایل در هر دو شاخه حذف شده است.
        }
        else if (currentFile != nullptr &&
                 targetFile != nullptr &&
                 currentFile->file == targetFile->file)
        {
            mergedSnapshot.push_back(*currentFile);
        }

        // تغییرات متناقض
        else
{
    conflictPaths.push_back(path);
}
    }

return conflictPaths.empty();
}
bool Repository::threeWayMerge(
    const string& branchName,
    FileSystem& fileSystem,
    const string& message,
    const string& timestamp)
{
    // Check repository
    if (!initialized)
    {
        throw runtime_error(
            "Repository is not initialized!");
    }

    // Check detached HEAD
    if (detachedHead)
    {
        throw runtime_error(
            "Cannot merge while HEAD is detached.");
    }

    // Check another merge
    if (mergeInProgress)
    {
        throw runtime_error(
            "Another merge is already in progress.");
    }

    // Check target branch
    Branch* targetBranch =
        getBranchByName(branchName);

    if (targetBranch == nullptr)
    {
        throw runtime_error(
            "Branch does not exist.");
    }

    if (branchName == currentBranch)
    {
        throw runtime_error(
            "Cannot merge the current branch into itself.");
    }

    // Get commit IDs
    int currentCommitId = getCurrentCommitId();
    int targetCommitId = targetBranch->getCommitId();

    if (currentCommitId == -1 ||
        targetCommitId == -1)
    {
        throw runtime_error(
            "Both branches must have commits.");
    }
    // Check whether target branch is already merged
if (isAncestor(targetCommitId, currentCommitId))
{
    cout << "Already up to date." << endl;
    return true;
}


    // Get current commit
    const Commit* currentCommit =
        getCommitById(currentCommitId);

    const Commit* targetCommit =
        getCommitById(targetCommitId);

    if (currentCommit == nullptr ||
        targetCommit == nullptr)
    {
        throw runtime_error(
            "Branch commit does not exist.");
    }

    // Get current snapshot
    vector<StagedFile> currentSnapshot =
        currentCommit->getSnapshot();

    // Check working directory
    vector<StagedFile> workingFiles =
        fileSystem.getAllFilesFromRoot();

    if (workingFiles.size() != currentSnapshot.size())
    {
        throw runtime_error(
            "You have uncommitted changes in working directory.");
    }

    for (const StagedFile& file : workingFiles)
    {
        const StagedFile* committedFile =
            findFileInSnapshot(currentSnapshot, file.path);

        if (committedFile == nullptr ||
            !(committedFile->file == file.file))
        {
            throw runtime_error(
                "You have uncommitted changes in working directory.");
        }
    }

    // Check staging area
    vector<StagedFile> stagedFiles =
        stagingArea.getStagedFiles();

    if (stagedFiles.size() != currentSnapshot.size() ||
        !stagingArea.getDeletedPaths().empty())
    {
        throw runtime_error(
            "You have staged changes. Commit or reset them first.");
    }

    for (const StagedFile& file : stagedFiles)
    {
        const StagedFile* committedFile =
            findFileInSnapshot(currentSnapshot, file.path);

        if (committedFile == nullptr ||
            !(committedFile->file == file.file))
        {
            throw runtime_error(
                "You have staged changes. Commit or reset them first.");
        }
    }

    // Find common ancestor
    int mergeBaseId =
        findMergeBase(currentCommitId, targetCommitId);

    if (mergeBaseId == -1)
    {
        throw runtime_error(
            "No common ancestor found.");
    }

    // Get base commit
    const Commit* baseCommit =
        getCommitById(mergeBaseId);

    if (baseCommit == nullptr)
    {
        throw runtime_error(
            "Base commit does not exist.");
    }

    // Get snapshots
    vector<StagedFile> baseSnapshot =
        baseCommit->getSnapshot();

    vector<StagedFile> targetSnapshot =
        targetCommit->getSnapshot();

    // Create merged snapshot
    vector<StagedFile> mergedSnapshot;

    vector<string> detectedConflicts;

    bool mergeSuccessful = buildMergedSnapshot(
        baseSnapshot,
        currentSnapshot,
        targetSnapshot,
        mergedSnapshot,
        detectedConflicts
    );

    // Handle conflicts
    if (!mergeSuccessful)
    {
        mergeInProgress = true;

        mergeTargetCommitId = targetCommitId;
        mergeMessage = message;

        mergeBaseSnapshot = baseSnapshot;
        mergeCurrentSnapshot = currentSnapshot;
        mergeTargetSnapshot = targetSnapshot;

        pendingMergeSnapshot = mergedSnapshot;

        conflictPaths = detectedConflicts;

        cout << "Merge conflicts detected!" << endl;

        for (const string& path : conflictPaths)
        {
            cout << "Conflict in file: "
                 << path << endl;
        }

        return false;
    }

    // Restore merged snapshot
    fileSystem.restoreSnapshot(
        currentSnapshot,
        mergedSnapshot
    );

    // Create merge commit
    createMergeCommit(
        currentCommitId,
        targetCommitId,
        message,
        "",
        timestamp,
        mergedSnapshot
    );

    cout << "Three-way merge completed successfully."
         << endl;

    return true;
}
bool Repository::hasMergeConflict() const
{
    return !conflictPaths.empty();
}
bool Repository::resolveMergeConflict(
    const string& path,
    const string& choice,
    FileSystem& fileSystem)
{
    if (!mergeInProgress)
    {
        throw runtime_error(
            "No merge is currently in progress.");
    }

    bool foundConflict = false;

    for (const string& conflictPath : conflictPaths)
    {
        if (conflictPath == path)
        {
            foundConflict = true;
            break;
        }
    }

    if (!foundConflict)
    {
        throw runtime_error(
            "This file has no merge conflict.");
    }

    if (choice != "ours" && choice != "theirs")
    {
        throw runtime_error(
            "Choice must be ours or theirs.");
    }

    const vector<StagedFile>& selectedSnapshot =
        (choice == "ours")
            ? mergeCurrentSnapshot
            : mergeTargetSnapshot;

    const StagedFile* selectedFile =
        findFileInSnapshot(selectedSnapshot, path);

    const StagedFile* currentFile =
        findFileInSnapshot(pendingMergeSnapshot, path);

    if (currentFile != nullptr)
    {
        for (int i = 0; i < (int)pendingMergeSnapshot.size(); i++)
        {
            if (pendingMergeSnapshot[i].path == path)
            {
                pendingMergeSnapshot.erase(
                    pendingMergeSnapshot.begin() + i);
                break;
            }
        }
    }

    if (selectedFile != nullptr)
    {
        pendingMergeSnapshot.push_back(*selectedFile);
    }

    for (int i = 0; i < (int)conflictPaths.size(); i++)
    {
        if (conflictPaths[i] == path)
        {
            conflictPaths.erase(conflictPaths.begin() + i);
            break;
        }
    }

    return true;
}
bool Repository::continueMerge(
    const string& timestamp,
    FileSystem& fileSystem)
{
    // بررسی اینکه آیا عملیات Merge در حال انجام است
    if (!mergeInProgress)
    {
        throw runtime_error(
            "No merge is currently in progress.");
    }

    // بررسی اینکه تمام تعارض‌ها حل شده‌اند
    if (!conflictPaths.empty())
    {
        throw runtime_error(
            "You must resolve all merge conflicts first.");
    }

    // هنگام Detached HEAD اجازه ادامه Merge نداریم
    if (detachedHead)
    {
        throw runtime_error(
            "Cannot continue merge while HEAD is detached.");
    }

    // دریافت شناسه Commit فعلی
    int currentCommitId = getCurrentCommitId();

    if (currentCommitId == -1)
    {
        throw runtime_error(
            "Current branch has no commit.");
    }

    // بررسی وجود شاخه فعلی
    Branch* current = getBranchByName(currentBranch);

    if (current == nullptr)
    {
        throw runtime_error(
            "Current branch does not exist.");
    }

    // بررسی اینکه شاخه در طول Merge تغییر نکرده باشد
    if (current->getCommitId() != currentCommitId)
    {
        throw runtime_error(
            "Current branch has changed during merge.");
    }

    // دریافت اطلاعات Commit فعلی و شاخه مقصد
    const Commit* currentCommit =
        getCommitById(currentCommitId);

    const Commit* targetCommit =
        getCommitById(mergeTargetCommitId);

    if (currentCommit == nullptr ||
        targetCommit == nullptr)
    {
        throw runtime_error(
            "Merge commit information is invalid.");
    }

    // بررسی فایل‌های Workspace
    vector<StagedFile> workingFiles =
        fileSystem.getAllFilesFromRoot();

    if (workingFiles.size() != mergeCurrentSnapshot.size())
    {
        throw runtime_error(
            "Working directory changed during merge.");
    }

    for (const StagedFile& file : workingFiles)
    {
        const StagedFile* oldFile =
            findFileInSnapshot(
                mergeCurrentSnapshot,
                file.path
            );

        if (oldFile == nullptr ||
            !(oldFile->file == file.file))
        {
            throw runtime_error(
                "Working directory changed during merge.");
        }
    }

    // بررسی Staging Area
    vector<StagedFile> stagedFiles =
        stagingArea.getStagedFiles();

    if (stagedFiles.size() != mergeCurrentSnapshot.size() ||
        !stagingArea.getDeletedPaths().empty())
    {
        throw runtime_error(
            "Staging area changed during merge.");
    }

    for (const StagedFile& file : stagedFiles)
    {
        const StagedFile* oldFile =
            findFileInSnapshot(
                mergeCurrentSnapshot,
                file.path
            );

        if (oldFile == nullptr ||
            !(oldFile->file == file.file))
        {
            throw runtime_error(
                "Staging area changed during merge.");
        }
    }

    // اعمال Snapshot نهایی روی Workspace
    fileSystem.restoreSnapshot(
        mergeCurrentSnapshot,
        pendingMergeSnapshot
    );

    // ساخت Merge Commit با دو والد
    createMergeCommit(
        currentCommitId,
        mergeTargetCommitId,
        mergeMessage,
        "",
        timestamp,
        pendingMergeSnapshot
    );

    // پایان عملیات Merge
    mergeInProgress = false;
    mergeTargetCommitId = -1;
    mergeMessage = "";

    // پاک کردن اطلاعات موقت Merge
    mergeBaseSnapshot.clear();
    mergeCurrentSnapshot.clear();
    mergeTargetSnapshot.clear();
    pendingMergeSnapshot.clear();
    conflictPaths.clear();

    return true;
}
bool Repository::isMergeInProgress() const
{
    return mergeInProgress;
}
bool Repository::sameSnapshot(
    const vector<StagedFile>& first,
    const vector<StagedFile>& second) const
{
    if (first.size() != second.size())
    {
        return false;
    }

    for (const StagedFile& file1 : first)
    {
        bool found = false;

        for (const StagedFile& file2 : second)
        {
            if (file1.path == file2.path &&
                file1.file == file2.file)
            {
                found = true;
                break;
            }
        }

        if (!found)
        {
            return false;
        }
    }

    return true;
}