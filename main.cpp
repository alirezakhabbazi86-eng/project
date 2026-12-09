#include <iostream>
#include "UserConfig.h"
using namespace std;


int main()
{
    UserConfig user;

    user.setUserName("");
    user.setUserEmail("");

    cout << user.getUserName() << endl;
    cout << user.getUserEmail() << endl;

    return 0;
}