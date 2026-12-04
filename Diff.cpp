
#include "Diff.h"
#include <iostream>
#include <algorithm>

using namespace std;

void Diff::compare(const vector<string>& oldLines,
                   const vector<string>& newLines)
{
    size_t maxLines = max(oldLines.size(), newLines.size());

    for (size_t i = 0; i < maxLines; i++)
    {
        if (i < oldLines.size() && i < newLines.size())
        {
            if (oldLines[i] != newLines[i])
            {
                cout << "-" << oldLines[i] << endl;
                cout << "+" << newLines[i] << endl;
            }
        }
        else if (i < oldLines.size())
        {
            cout << "-" << oldLines[i] << endl;
        }
        else
        {
            cout << "+" << newLines[i] << endl;
        }
    }
}
