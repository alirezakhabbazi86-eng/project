#include <iostream>
#include "Repository.h"

using namespace std;

int main()
{
    Repository repo;

    repo.init();

    repo.createBranch("main");
    repo.createBranch("dev");

    cout << "\n--- Test 1: Switch branch ---" << endl;
    repo.checkout("dev");

    cout << "\n--- Test 2: Same branch ---" << endl;
    repo.checkout("dev");

    cout << "\n--- Test 3: Nonexistent branch ---" << endl;
    repo.checkout("student");

    return 0;
}