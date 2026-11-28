
#ifndef COMMIT_H
#define COMMIT_H

#include <string>

using namespace std;

class Commit
{
private:
    int id;
    int parentId;

    string message;
    string author;
    string timestamp;
    int secondParentId;

public:
   Commit(int id, int parentId, int secondParentId,const string& message,const string& author,const string& timestamp);

    int getId() const;
    int getParentId() const;
    int getSecondParentId() const;
    string getMessage() const;
    string getAuthor() const;
    string getTimestamp() const;
};

#endif
