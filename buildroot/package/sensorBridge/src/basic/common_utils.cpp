
#include "basic/common_utils.h"
#include <ctime>
#include <chrono>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <unistd.h>

int run_system_cmd(const char *command, char *result, int size) {
    char *pTemp = result;
    int tempSize = size;
    int rc;
    FILE *fp;
    fp = popen(command, "r");
    if (NULL == fp) {
        perror("popen failed");
        return -1;
    }
    while (tempSize > 1 && fgets(pTemp, tempSize, fp) != NULL) {
        if(strlen(pTemp) == 0){
            break;
        }
        tempSize -= strlen(pTemp);
        pTemp += strlen(pTemp);
    }

    rc = pclose(fp);
    if (-1 == rc) {
        perror("pclose failed");
    }
    return rc;
}

int run_cmd_and_get_res(const char *cmd, std::string &result) {
    char temp[128] = {0};
    if (run_system_cmd(cmd, temp, sizeof(temp) - 1) != 0) {
        return -1;
    }
    result.append(temp);
    return 0;
}

std::string GetCurrentTimeString() {
    // 获取当前时间
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    
    // 转换为本地时间
    std::tm tm_struct;
    localtime_r(&time, &tm_struct);
    
    // 格式化为 "YYYY-MM-DD HH:MM:SS"
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tm_struct);
    
    return std::string(buffer);
}


int GetMacAddress(const char *ifname, char *mac_str)
{
    struct ifreq ifr;
    int fd;
    int ret;

    if (ifname == NULL || mac_str == NULL) {
        return -1;
    }

    // 创建 socket
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        return -1;
    }

    // 准备请求结构体
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
    ifr.ifr_name[IFNAMSIZ - 1] = '\0';

    // 获取 MAC 地址
    ret = ioctl(fd, SIOCGIFHWADDR, &ifr);
    close(fd);

    if (ret < 0) {
        return -1;
    }

    // 提取 MAC 地址并格式化（去掉冒号，大写）
    unsigned char *mac = (unsigned char *)ifr.ifr_hwaddr.sa_data;
    snprintf(mac_str, 13, "%02X%02X%02X%02X%02X%02X",
             mac[0], mac[1], mac[2],
             mac[3], mac[4], mac[5]);

    return 0;
}