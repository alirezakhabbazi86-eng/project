
#include <iostream>
#include <string>
#include <vector>
#include <ctime>
#include <exception>
#include <stdexcept>

#include "FileSystem.h"
#include "Repository.h"
#include "ConfigCommand.h"
#include "Commit.h"
#include "Diff.h"

using namespace std;

// حذف فاصله‌های ابتدا و انتهای متن
string trim(const string& text)
{
    size_t start = text.find_first_not_of(" \t\r\n");

    if (start == string::npos)
        return "";

    size_t end = text.find_last_not_of(" \t\r\n");

    return text.substr(start, end - start + 1);
}

// دریافت محتوای بین علامت نقل قول
string removeQuotes(const string& text)
{
    string result = trim(text);

    if (result.size() >= 2 &&
        result.front() == '"' &&
        result.back() == '"')
    {
        return result.substr(1, result.size() - 2);
    }

    return result;
}

// پیدا کردن فایل بر اساس مسیر
const StagedFile* findFileByPath(
    const vector<StagedFile>& files,
    const string& path)
{
    for (const StagedFile& item : files)
    {
        if (item.path == path)
            return &item;
    }

    return nullptr;
}

// دریافت Snapshot آخرین کامیت شاخه فعلی
vector<StagedFile> getLastSnapshot(Repository& repo)
{
    vector<StagedFile> snapshot;

    int commitId = repo.getCurrentCommitId();

    if (commitId == -1)
        return snapshot;

    const Commit* commit = repo.getCommitById(commitId);

    if (commit != nullptr)
        snapshot = commit->getSnapshot();

    return snapshot;
}

// دریافت تاریخ و زمان
string getCurrentTime()
{
    time_t now = time(nullptr);

    string result = ctime(&now);

    if (!result.empty() && result.back() == '\n')
        result.pop_back();

    return result;
}

int main()
{
    FileSystem fileSystem;
    Repository repo;

    CONFIGCOMMAND configCommand(repo.getUserConfig());

    string input;

    cout << "====================================" << endl;
    cout << "       Git Simulator" << endl;
    cout << "====================================" << endl;

    cout << "Type 'exit' to close the program." << endl;

    while (true)
    {
        cout << "\n" << fileSystem.pwd() << " $ ";

        getline(cin, input);

        input = trim(input);

        if (input.empty())
            continue;

        if (input == "exit")
            break;

        try
        {
            size_t space = input.find(' ');

            string command = input.substr(0, space);

            string arguments = "";

            if (space != string::npos)
                arguments = trim(input.substr(space + 1));

            // pwd
            if (command == "pwd")
            {
                cout << fileSystem.pwd() << endl;
            }

            // mkdir
            else if (command == "mkdir")
            {
                fileSystem.createDirectory(arguments);
                cout << "Directory created." << endl;
            }

            // cd
            else if (command == "cd")
            {
                fileSystem.changeDirectory(arguments);
            }

            // ls
            else if (command == "ls")
            {
                vector<string> items = fileSystem.list();

                for (const string& item : items)
                    cout << item << endl;
            }

            // touch
            else if (command == "touch")
            {
                fileSystem.createFile(arguments);
                cout << "File created." << endl;
            }

            // cat
            else if (command == "cat")
            {
                vector<string> content =
                    fileSystem.readFile(arguments);

                for (const string& line : content)
                    cout << line << endl;
            }

            // rm
            else if (command == "rm")
            {
                fileSystem.removeFile(arguments);
                cout << "File removed." << endl;
            }

            // echo
            else if (command == "echo")
            {
                size_t appendPosition = arguments.find(">>");
                size_t writePosition = arguments.find(">");

                if (appendPosition != string::npos)
                {
                    string content =
                        removeQuotes(arguments.substr(0, appendPosition));

                    string fileName =
                        trim(arguments.substr(appendPosition + 2));

                    fileSystem.appendToFile(fileName, content);
                }
                else if (writePosition != string::npos)
                {
                    string content =
                        removeQuotes(arguments.substr(0, writePosition));

                    string fileName =
                        trim(arguments.substr(writePosition + 1));

                    fileSystem.writeFile(fileName, content);
                }
                else
                {
                    cout << removeQuotes(arguments) << endl;
                }
            }

            // دستورات Git
            else if (command == "git")
            {
                size_t gitSpace = arguments.find(' ');

                string gitCommand = arguments.substr(0, gitSpace);

                string gitArguments = "";

                if (gitSpace != string::npos)
                    gitArguments = trim(arguments.substr(gitSpace + 1));

                // git config
                if (gitCommand == "config")
                {
                    size_t configSpace = gitArguments.find(' ');

                    if (configSpace == string::npos)
                    {
                        cout << "Invalid config command." << endl;
                        continue;
                    }

                    string key =
                        gitArguments.substr(0, configSpace);

                    string value =
                        removeQuotes(gitArguments.substr(configSpace + 1));

                    configCommand.execute(key, value);

                    cout << "Configuration saved." << endl;
                }

                // git init
                else if (gitCommand == "init")
                {
                    repo.init();

                    cout << "Initialized empty Git repository."
                         << endl;
                }

                // سایر دستورات Git
                else
                {
                    if (!repo.isInitialized())
                    {
                        throw runtime_error(
                            "Repository is not initialized!");
                    }

                    vector<StagedFile> snapshot =
                        getLastSnapshot(repo);

                    // git add
                    if (gitCommand == "add")
                    {
                        if (gitArguments.empty())
                        {
                            throw runtime_error(
                                "File path cannot be empty!");
                        }

                        if (gitArguments == ".")
                        {
                            fileSystem.gitAddAll(
                                repo.getStagingArea(),
                                snapshot
                            );
                        }
                        else
                        {
                            fileSystem.gitAdd(
                                gitArguments,
                                repo.getStagingArea(),
                                snapshot
                            );
                        }

                        cout << "Changes added to staging area."
                             << endl;
                    }

                    // git diff
                    else if (gitCommand == "diff")
                    {
                        vector<StagedFile> stagingFiles = snapshot;

                        vector<StagedFile> stagedFiles =
                            repo.getStagingArea().getStagedFiles();

                        for (const StagedFile& staged : stagedFiles)
                        {
                            bool found = false;

                            for (StagedFile& item : stagingFiles)
                            {
                                if (item.path == staged.path)
                                {
                                    item.file = staged.file;
                                    found = true;
                                    break;
                                }
                            }

                            if (!found)
                                stagingFiles.push_back(staged);
                        }

                        const vector<string>& deletedPaths =
                            repo.getStagingArea().getDeletedPaths();

                        for (const string& deletedPath : deletedPaths)
                        {
                            for (size_t i = 0; i < stagingFiles.size(); i++)
                            {
                                if (stagingFiles[i].path == deletedPath)
                                {
                                    stagingFiles.erase(
                                        stagingFiles.begin() + i
                                    );

                                    break;
                                }
                            }
                        }

                        vector<StagedFile> currentFiles =
                            fileSystem.getAllFilesFromRoot();

                        bool hasDifference = false;

                        for (const StagedFile& staged : stagingFiles)
                        {
                            const StagedFile* current =
                                findFileByPath(
                                    currentFiles,
                                    staged.path
                                );

                            if (current == nullptr)
                            {
                                cout << "--- "
                                     << staged.path << endl;

                                for (const string& line :
                                     staged.file.getContent())
                                {
                                    cout << "-" << line << endl;
                                }

                                hasDifference = true;
                            }
                            else
                            {
                                vector<string> oldLines =
                                    staged.file.getContent();

                                vector<string> newLines =
                                    current->file.getContent();

                                if (oldLines != newLines)
                                {
                                    cout << "Diff: "
                                         << staged.path << endl;

                                    Diff::compare(
                                        oldLines,
                                        newLines
                                    );

                                    hasDifference = true;
                                }
                            }
                        }

                        for (const StagedFile& current : currentFiles)
                        {
                            const StagedFile* staged =
                                findFileByPath(
                                    stagingFiles,
                                    current.path
                                );

                            if (staged == nullptr)
                            {
                                cout << "+++ "
                                     << current.path << endl;

                                for (const string& line :
                                     current.file.getContent())
                                {
                                    cout << "+" << line << endl;
                                }

                                hasDifference = true;
                            }
                        }

                        if (!hasDifference)
                        {
                            cout << "No differences found." << endl;
                        }
                    }

                    // git reset
                    else if (gitCommand == "reset")
                    {
                        if (gitArguments.empty())
                        {
                            throw runtime_error(
                                "File path cannot be empty!");
                        }

                        fileSystem.gitReset(
                            gitArguments,
                            repo.getStagingArea(),
                            snapshot
                        );

                        cout << "Changes unstaged." << endl;
                    }

                    // git commit
                    else if (gitCommand == "commit")
                    {
                        if (repo.hasMergeConflict())
                        {
                            throw runtime_error(
                                "Resolve merge conflicts first.");
                        }

                        if (gitArguments.find("-m ") != 0)
                        {
                            cout << "Usage: git commit -m \"message\""
                                 << endl;
                            continue;
                        }

                        string message =
                            removeQuotes(gitArguments.substr(3));

                        string author =
                            repo.getUserConfig().getUserName() +
                            " <" +
                            repo.getUserConfig().getUserEmail() +
                            ">";

                        repo.createCommit(
                            message,
                            author,
                            getCurrentTime()
                        );

                        cout << "Commit created successfully."
                             << endl;
                    }

                    // git status
                    else if (gitCommand == "status")
                    {
                        repo.status(fileSystem);
                    }

                    // git log
                    else if (gitCommand == "log")
                    {
                        repo.log();
                    }

                    // git branch
                    else if (gitCommand == "branch")
                    {
                        if (gitArguments.empty())
                        {
                            repo.listBranches();
                        }
                        else if (gitArguments.find("-d ") == 0)
                        {
                            if (repo.hasMergeConflict())
                            {
                                throw runtime_error(
                                    "Cannot delete a branch during merge.");
                            }

                            string branchName =
                                trim(gitArguments.substr(3));

                            if (branchName.empty())
                            {
                                throw runtime_error(
                                    "Branch name cannot be empty!");
                            }

                            if (!repo.deleteBranch(branchName))
                            {
                                throw runtime_error(
                                    "Branch not found or cannot be deleted!");
                            }
                        }
                        else
                        {
                            repo.createBranch(gitArguments);

                            cout << "Branch created successfully."
                                 << endl;
                        }
                    }

                    // git checkout
                    else if (gitCommand == "checkout")
                    {
                        if (gitArguments.empty())
                        {
                            throw runtime_error(
                                "Checkout target cannot be empty!");
                        }

                        vector<StagedFile> previousSnapshot =
                            getLastSnapshot(repo);

                        if (!repo.checkout(gitArguments))
                        {
                            throw runtime_error(
                                "Branch or commit not found!");
                        }

                        vector<StagedFile> targetSnapshot =
                            getLastSnapshot(repo);

                        fileSystem.restoreSnapshot(
                            previousSnapshot,
                            targetSnapshot
                        );

                        if (repo.isDetachedHead())
                        {
                            cout << "HEAD is now at "
                                 << repo.getCurrentCommitId()
                                 << " (Detached HEAD)." << endl;
                        }
                        else
                        {
                            cout << "Switched to branch '"
                                 << repo.getCurrentBranch()
                                 << "'." << endl;
                        }
                    }

                    // git merge
                    else if (gitCommand == "merge")
                    {
                        if (gitArguments.empty())
                        {
                            throw runtime_error(
                                "Merge argument cannot be empty!");
                        }

                        // انتخاب نسخه شاخه فعلی
                        else if (gitArguments.compare(0, 7, "--ours ") == 0)
                        {
                            string path =
                                trim(gitArguments.substr(7));

                            if (path.empty())
                            {
                                throw runtime_error(
                                    "File path cannot be empty!");
                            }

                            repo.resolveMergeConflict(
                                path,
                                "ours",
                                fileSystem
                            );

                            cout << "Conflict resolved using ours: "
                                 << path << endl;
                        }

                        // انتخاب نسخه شاخه مقصد
                        else if (gitArguments.compare(0, 9, "--theirs ") == 0)
                        {
                            string path =
                                trim(gitArguments.substr(9));

                            if (path.empty())
                            {
                                throw runtime_error(
                                    "File path cannot be empty!");
                            }

                            repo.resolveMergeConflict(
                                path,
                                "theirs",
                                fileSystem
                            );

                            cout << "Conflict resolved using theirs: "
                                 << path << endl;
                        }

                        // ادامه Merge
                        else if (gitArguments == "--continue")
                        {
                            bool completed = repo.continueMerge(
                                getCurrentTime(),
                                fileSystem
                            );

                            if (completed)
                            {
                                cout << "Merge completed successfully."
                                     << endl;
                            }
                        }

                        // Merge معمولی
                        else
                        {
                            int previousCommitId =
                                repo.getCurrentCommitId();

                            bool merged = repo.fastForwardMerge(
                                gitArguments,
                                fileSystem
                            );

                            int newCommitId =
                                repo.getCurrentCommitId();

                            if (merged)
                            {
                                if (previousCommitId == newCommitId)
                                {
                                    cout << "Already up to date."
                                         << endl;
                                }
                                else
                                {
                                    cout << "Fast-forward merge completed successfully."
                                         << endl;
                                }
                            }
                            else
                            {
                                cout << "Fast-forward is not possible."
                                     << endl;

                                string mergeMessage =
                                    "Merge branch '" + gitArguments + "'";

                                bool threeWayMerged =
                                    repo.threeWayMerge(
                                        gitArguments,
                                        fileSystem,
                                        mergeMessage,
                                        getCurrentTime()
                                    );

                                if (threeWayMerged)
                                {
                                    int newCommitId =
                                        repo.getCurrentCommitId();

                                    if (previousCommitId != newCommitId)
                                    {
                                        cout << "Merge completed successfully."
                                             << endl;
                                    }
                                }
                            }
                        }
                    }

                    else
                    {
                        cout << "Unknown Git command." << endl;
                    }
                }
            }

            else
            {
                cout << "Unknown command." << endl;
            }
        }
        catch (const exception& error)
        {
            cout << "Error: " << error.what() << endl;
        }
    }

    cout << "Git Simulator closed." << endl;

    return 0;
}
