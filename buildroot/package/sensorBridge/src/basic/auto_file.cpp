/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_file.cpp
创建作者:
创建日期:2020/01/01
文件功能:   提供通用文件及文件夹相关操作
文件版本:v1.0
****************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>
#include "basic/auto_crc.h"
#include "basic/auto_file.h"
#include "basic/auto_free.h"
#include "basic/auto_print.h"
#include "basic/auto_exception.h"

#undef TAG
#define TAG "FileBase:"

FileBase::FileBase(const s8* path, bool open) {
    m_file_ctrl.fd = NULL_FD;
    m_file_ctrl.path = path;
    if (open) {
        this->Open();
    }
}

FileBase::~FileBase() {
    this->Close();
}

FileBase::operator bool() const {
    return (m_file_ctrl.fd != NULL_FD);
}

bool FileBase::Open() {
    if (m_file_ctrl.fd != NULL_FD) {
        return true;
    }
    //先强制创建文件所在的文件夹
    std::string dir_path = m_file_ctrl.path.substr(0, m_file_ctrl.path.rfind("/") + 1);
    //LogD(TAG, "创建文件所在文件夹(%s)\n", dir_path.c_str());
    if (false == DirFileBase::MakeDir(dir_path.c_str())) {
        return false;
    }

    const s8* path = m_file_ctrl.path.c_str();
    if ((m_file_ctrl.fd = fopen(path, "r+b")) == NULL_FD) {
        LogD(TAG, "%s not exist, create now\n", path);
        if ((m_file_ctrl.fd = fopen(path, "w+b")) == NULL_FD) {
            LogE_R(TAG, "%s create failed\n", path);
            return false;
        }else {
            LogD(TAG, "%s create success\n", path);
            return true;
        }
    }
    return true;
}

bool FileBase::Close() {
    if (m_file_ctrl.fd == NULL_FD) {
        return true;
    }
    if (fsync(fileno(m_file_ctrl.fd)) < 0) {
        return false;
    }
    if (fclose(m_file_ctrl.fd) < 0) {
        return false;
    }
    m_file_ctrl.fd = NULL_FD;
    return true;
}

bool FileBase::Exists() {
    return Exists(m_file_ctrl.path.c_str());
}

const std::string& FileBase::Path() const {
    return m_file_ctrl.path;
}

s32 FileBase::Size() const {
    if (m_file_ctrl.fd == NULL_FD) {
        return -1;
    }
    struct stat attr;
    if (lstat(m_file_ctrl.path.c_str(), &attr) != 0) {
        return -1;
    }
    return attr.st_size;
}

void FileBase::Seek(s32 off, SeekType seek_type) {
    fseek(m_file_ctrl.fd, off, seek_type);
}

s32 FileBase::Read(void* buf, u32 size) {
    if (nullptr == buf) {
        return -1;
    }
    return fread(buf, 1, size, m_file_ctrl.fd);
}

bool FileBase::Write(const void* buf, u32 size) {
    if (nullptr == buf) {
        return -1;
    }
    return ((size > fwrite(buf, 1, size, m_file_ctrl.fd)) ? false : true);
}

bool FileBase::Write(const s8* s) {
    return this->Write(s, strlen(s));
}

bool FileBase::Write(s8 c) {
    return this->Write(&c, 1);
}

bool FileBase::Exists(const s8* path) {
    return ((-1 != access(path, F_OK)) ? true : false);
}

s32 FileBase::Size(const s8* path) {
    if (path == nullptr) {
        return -1;
    }
    struct stat attr;
    if (lstat(path, &attr) != 0) {
        return 0;
    }
    return attr.st_size;
}

s64 FileBase::GetModifiedTime(const s8* path) {
    if ((nullptr == path) || (strlen(path) == 0)) {
        return -1;
    }

    struct stat attr;
    if (lstat(path, &attr) != 0) {
        return -1;
    }
    return attr.st_mtime;
}

s64 FileBase::GetCreateTime(const s8* path) {
    if ((nullptr == path) || (strlen(path) == 0)) {
        return -1;
    }

    struct stat attr;
    if (lstat(path, &attr) != 0) {
        return -1;
    }
    return attr.st_ctime;
}

bool FileBase::Remove(const s8* path, bool rf) {
    if ((nullptr == path) || (strlen(path) == 0)) {
        return false;
    }

    if (!FileBase::Exists(path)) {
        return true;
    }

    if (!rf) {
        if (DirFileBase::IsDir(path)) {
            return (rmdir(path) == 0);
        }
        return (unlink(path) == 0);
    }
    else {
        std::string cmd;
        cmd.append("rm -rf \"").append(path).append("\"");
        return (system(cmd.c_str()) != -1);
    }
}

bool FileBase::Rename(const s8* from, const s8* to) {
    if ((nullptr == from) || (strlen(from) == 0) || (nullptr == to) || (strlen(to) == 0)) {
        return false;
    }

    return (rename(from, to) == 0);
}

std::string FileBase::ReadLink(const s8* link_path) {
    s8* link_str = new s8[256];
    AutoFree auto_free([ = ] { delete[] link_str; });
    memset(link_str, 0x00, 256);
    s32 ret = readlink(link_path, link_str, 256);
    if (ret < 0) {
        return std::string();
    }
    return link_str;
}

s32 FileBase::SymLink(const s8* actual_path, const s8* sym_path) {
    return symlink(actual_path, sym_path);
}

/*****************************************************************/

DirFileBase::DirFileBase(const s8* path, bool open) {
    m_dir.path = path;
    if (open) {
        this->OpenDir();
    }
}

DirFileBase::~DirFileBase() {
    this->CloseDir();
}

bool DirFileBase::OpenDir() {
    m_dir.fd = opendir(m_dir.path.c_str());
    return (m_dir.fd == nullptr ? false : true);
}

bool DirFileBase::CloseDir() {
    return (closedir(m_dir.fd) == -1 ? false : true);
}

Dirent* DirFileBase::ReadDir(const s8* name_suffix) {
    m_file_handle = nullptr;
    //没有筛选后缀名条件
    if (name_suffix == nullptr) {
        return m_file_handle;
    }
    while (true) {
        //目录已经读空，没有文件了
        if ((m_file_handle = readdir(m_dir.fd)) == nullptr) {
            return nullptr;
        }
        //去除非常规文件
        if (m_file_handle->d_type != DT_REG) {
            continue;
        }

        //匹配后缀名
        std::string name = m_file_handle->d_name;
        u32 index = 0;
        if ((index = name.rfind(".")) == name.npos) {
            continue;
        }
        std::string suffix = name.substr(index + 1);
        if (suffix.find(name_suffix) == suffix.npos) {
            continue;
        }
        return m_file_handle;
    }
    return nullptr;
}

Dirent* DirFileBase::ReadDir(u8 placeholder, const s8* name_contain) {
    m_file_handle = nullptr;
    //没有筛选后缀名条件
    if (name_contain == nullptr) {
        return m_file_handle;
    }
    while (true) {
        //目录已经读空，没有文件了
        if ((m_file_handle = readdir(m_dir.fd)) == nullptr) {
            return nullptr;
        }
        //去除非常规文件
        if (m_file_handle->d_type != DT_REG) {
            continue;
        }
        //匹配后缀名
        std::string name = m_file_handle->d_name;
        if (name.find(name_contain) == name.npos) {
            continue;
        }
        return m_file_handle;
    }
    return nullptr;
}

Dirent* DirFileBase::ReadDir(u8 type) {
    m_file_handle = nullptr;
    while (true) {
        //目录已经读空，没有文件了
        if ((m_file_handle = readdir(m_dir.fd)) == nullptr) {
            return nullptr;
        }
        //去除非常规文件
        if (m_file_handle->d_type != type) {
            continue;
        }
        return m_file_handle;
    }
}

bool DirFileBase::IsDir(const s8* path) {
    if ((nullptr == path) || (strlen(path) == 0)) {
        return false;
    }

    struct stat attr;
    if (lstat(path, &attr) != 0) {
        return false;
    }
    return S_ISDIR(attr.st_mode);
}

bool DirFileBase::MakeDir(const s8* path) {
    if (path == nullptr) {
        return false;
    }
    if (access(path, F_OK) == 0) {  /*已经存在，直接获取key*/
        return true;
    }
    s8* name = new s8[strlen(path) + 1];
    AutoFree auto_free([&] { delete[] name; });

    memcpy(name, path, strlen(path));
    for (u32 i = 1; i < strlen(path); i++) {
        if (name[i] == '/') {
            name[i] = 0;
            if (access(name, F_OK) != 0) {
                if (mkdir(name, 0777) == -1) {
                    LogE_R("mkdir error:%s", name);
                    return false;
                }
            }
            name[i] = '/';
        }
    }
    if (access(path, F_OK) == 0) {
        return true;
    }
    else {
        return false;
    }
}
