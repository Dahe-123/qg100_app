/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_find.cpp
创建作者:
创建日期:2020/05/13
文件功能:
文件版本: v1.0
****************************************************************/
#include <string>
#include <regex>
#include "basic/auto_find.h"
#include "basic/auto_print.h"

#undef TAG
#define TAG "Regex:"

s32 AdvancedSearch::Search(const std::string& source, const std::string& dest) {
    size_t index = source.find(dest);
    if (index == std::string::npos) {
        return -1;
    }
    else {
        return index;
    }
}

s32 AdvancedSearch::Search(const s8* source, const s8* dest) {
    const s8* ret = strstr(source, dest);
    if (ret == nullptr) {
        return -1;
    }
    else {
        return ret - source;
    }
}

s32 AdvancedSearch::Search(const std::string& source, const std::string& partten,
                           std::vector<std::string>& match_strings) {
    std::regex r(partten);
    std::smatch sm;
    if (regex_search(source, sm, r)) {
        //有匹配
        for (u8 i = 0; i < sm.size(); ++i) {
            match_strings.push_back(sm[i]);
        }
        return match_strings.size();
    }
    else {
        return 0;
    }
}

