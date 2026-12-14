#ifndef REPOSITORY_H
#define REPOSITORY_H

#include <vector>
#include <string>
#include "FileSystem.h"
#include "Commit.h"
#include "Branch.h"
#include "UserConfig.h"
#include "StagingArea.h"

using namespace std;

class Repository
{
private:
    bool initialized;

    vector<Commit> commits;
    int nextCommitId;

    vector<Branch> branches;
    string currentBranch;

    UserConfig userConfig;
    StagingArea stagingArea;

    bool branchExists(const string& name) const;
   void collectAncestors(
    int startId,
    vector<int>& ancestors
) const;

int getAncestorDistance(
    int startId,
    int targetId
) const;

int findMergeBase(
    int firstCommitId,
    int secondCommitId
) const;
    bool detachedHead;
int detachedCommitId;

public:
    Repository();

    // Repository
    void init();
    bool isInitialized() const;

    // Commit
    void addCommit(const Commit& commit);
    int getCommitCount() const;
    int generateCommitId();

 Commit createCommit(int parentId,
                    const string& message,
                    const string& author,
                    const string& timestamp);

Commit createCommit(const string& message,
                    const string& author,
                    const string& timestamp);

    const Commit* getCommitById(int id) const;
    const Commit* getLastCommit() const;

   // Branch
void createBranch(const string& name);
void listBranches() const;

bool isDetachedHead() const;
int getCurrentCommitId() const;

Branch* getBranchByName(const string& name);

bool setCurrentBranch(const string& name);
string getCurrentBranch() const;

bool checkout(const string& branchName);
bool deleteBranch(const string& name);
    // UserConfig
    UserConfig& getUserConfig();
    const UserConfig& getUserConfig() const;

    // StagingArea
    StagingArea& getStagingArea();
    const StagingArea& getStagingArea() const;
    void status(const FileSystem& fileSystem) const;

    
    void log() const;
    bool isAncestor(int ancestorId, int commitId) const;

    //fastforward
   bool fastForwardMerge(const string& branchName,FileSystem& fileSystem); 

   Commit createMergeCommit(
    int parentId,
    int secondParentId,
    const string& message,
    const string& author,
    const string& timestamp,
    const vector<StagedFile>& snapshot
);
};

#endif
