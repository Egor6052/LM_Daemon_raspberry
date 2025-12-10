#ifndef MAIN_DECL_H
#define MAIN_DECL_H
#include <string>
#include "nlohmann/json.hpp"


std::string getCurrentDateTime();
bool ping_host(const std::string& host);

#endif

