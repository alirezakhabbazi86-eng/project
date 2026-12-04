#include <iostream>
#include "Repository.h"

using namespace std;

int main()
{
    Repository repo;
    repo.init();

    cout << "\n--- Test 1: Create branches ---" << endl;

    repo.createBranch("main");
    repo.createBranch("dev");

    cout << "\n--- Test 2: Create commit ---" << endl;

    repo.createCommit("First commit", "Ali", "2026");

    cout << "\n--- Test 3: Checkout dev ---" << endl;

    repo.checkout("dev");

    repo.createCommit("Dev commit", "Ali", "2026");

    cout << "\n--- Test 4: Checkout main ---" << endl;

    repo.checkout("main");

    cout << "\n--- Test 5: Delete current branch ---" << endl;

    repo.deleteBranch("main");

    cout << "\n--- Test 6: List branches ---" << endl;

    repo.listBranches();

    return 0;
}