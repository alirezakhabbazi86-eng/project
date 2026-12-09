
#include "ConfigCommand.h"
#include <stdexcept>

CONFIGCOMMAND::CONFIGCOMMAND(UserConfig& userConfig)
    : config(userConfig)
{
}

void CONFIGCOMMAND::execute(const std::string& key,
                            const std::string& value)
{
    if (value.empty())
    {
        throw std::invalid_argument("Config value cannot be empty!");
    }

    if (key == "user.name")
    {
        config.setUserName(value);
    }
    else if (key == "user.email")
    {
        config.setUserEmail(value);
    }
    else
    {
        throw std::invalid_argument("Invalid config key!");
    }
}
