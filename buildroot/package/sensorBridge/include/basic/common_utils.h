


#ifndef _COMMON_UTILS_H_
#define _COMMON_UTILS_H_

#include <stdio.h>
#include <string.h>
#include <string>



int run_system_cmd(const char *command, char *result, int size);
int run_cmd_and_get_res(const char *cmd, std::string &result);
std::string GetCurrentTimeString();
int GetMacAddress(const char *ifname, char *mac_str);










#endif