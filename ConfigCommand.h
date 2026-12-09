
#ifndef CONFIGCOMMAND_H
#define CONFIGCOMMAND_H

#include <string>
#include "UserConfig.h"

class CONFIGCOMMAND
{
private:
    UserConfig& config;

public:
    explicit CONFIGCOMMAND(UserConfig& userConfig);

    void execute(const std::string& key,
                 const std::string& value);
};

#endif
