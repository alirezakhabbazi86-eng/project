#include <iostream>
#include "Repository.h"

using namespace std;

int main()
{
    Repository repo;

    repo.init();

    repo.createBranch("main");
    repo.createBranch("dev");

    cout << "Current branch: "
         << repo.getCurrentBranch() << endl;

    repo.checkout("dev");

    cout << "Current branch: "
         << repo.getCurrentBranch() << endl;

    repo.checkout("main");

    cout << "Current branch: "
         << repo.getCurrentBranch() << endl;

    return 0;
}