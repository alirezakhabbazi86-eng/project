
#include <iostream>
#include "ConfigCommand.h"

int main()
{
    Repository repo;

CONFIGCOMMAND configCommand(repo);

configCommand.execute("user.name", "Ali");
configCommand.execute("user.email", "ali@gmail.com");

cout << repo.getUserConfig().getUserName() << endl;
cout << repo.getUserConfig().getUserEmail() << endl;

    return 0;
}
