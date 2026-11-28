#include <iostream>
#include "Repository.h"

using namespace std;

int main()
{
    Repository repo;

    repo.init();

    repo.createBranch("main");
    repo.createBranch("dev");

    cout << "\n--- Test 1: Delete current branch ---" << endl;
    repo.deleteBranch("main");

    cout << "\n--- Test 2: Delete other branch ---" << endl;
    repo.deleteBranch("dev");

    cout << "\n--- Test 3: Delete nonexistent branch ---" << endl;
    repo.deleteBranch("student");

    cout << "\n--- Branch list ---" << endl;
    repo.listBranches();

    return 0;
}