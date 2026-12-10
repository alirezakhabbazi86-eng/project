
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

// دریافت Snapshot آخرین کامیت شاخه فعلی

vector<StagedFile> getLastSnapshot(Repository& repo)
{
    vector<StagedFile> snapshot;

    // دریافت شناسه Commit جاری
    int commitId = repo.getCurrentCommitId();

    if (commitId == -1)
    {
        return snapshot;
    }

    // پیدا کردن Commit
    const Commit* commit =
        repo.getCommitById(commitId);

    if (commit != nullptr)
    {
        snapshot = commit->getSnapshot();
    }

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

            // git commands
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
                        const string prefix = "-m ";

                        if (gitArguments.find(prefix) != 0)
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

                            cout << "Branch deleted successfully."
                                 << endl;
                        }
                        else
                        {
                            repo.createBranch(gitArguments);

                            cout << "Branch created successfully."
                                 << endl;
                        }
                    }

                    
// git checkout
// git checkout
else if (gitCommand == "checkout")
{
    if (gitArguments.empty())
    {
        throw runtime_error(
            "Checkout target cannot be empty!");
    }

    // ذخیره وضعیت فایل‌های قبل از checkout
    vector<StagedFile> previousSnapshot =
        getLastSnapshot(repo);

    // تغییر HEAD یا شاخه
    if (!repo.checkout(gitArguments))
    {
        throw runtime_error(
            "Branch or commit not found!");
    }

    // دریافت Snapshot کامیت مقصد
    vector<StagedFile> targetSnapshot =
        getLastSnapshot(repo);

    // بازگردانی فایل‌های پوشه کاری
    fileSystem.restoreSnapshot(
        previousSnapshot,
        targetSnapshot
    );

    // نمایش نتیجه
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


                    else
                    {
                        cout << "Unknown git command." << endl;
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
