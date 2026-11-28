#include <iostream>
#include "Repository.h"

using namespace std;

int main()
{
    Repository repo;

    repo.init();

    repo.createBranch("main");

    cout << "Current branch: "
         << repo.getCurrentBranch() << endl;

    repo.createBranch("dev");

    cout << "Current branch after creating dev: "
         << repo.getCurrentBranch() << endl;

    return 0;
}