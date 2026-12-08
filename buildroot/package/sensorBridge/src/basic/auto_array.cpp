/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_array.cpp
创建作者:
创建日期:2020/04/01
文件功能:
文件版本: v1.0
****************************************************************/
#include "app_divide.h"
#include "basic/auto_array.h"
#include "basic/auto_exception.h"
#include "basic/auto_print.h"

//发布版本号
const s8* g_ver_code_release = RELEASE_VERSION_CODE BASIC_RELEASE_VERSION;
const s8* g_ver_date_release = RELEASE_VERSION_DATE BASIC_RELEASE_DATE;

//内部版本号
const s8* g_ver_code_inside = INSIDE_VERSION_CODE BASIC_INSIDE_VERSION;
const s8* g_ver_date_inside = INSIDE_VERSION_DATE BASIC_INSIDE_DATE;

DynamicArray::DynamicArray()
    : m_curr_buffer_pointer(m_fix_buffer), m_used_pointer(m_fix_buffer),
      m_curr_size(DEFAULT_FIX_SIZE), m_used_size(0) {
    memset(m_fix_buffer, 0x00, sizeof(m_fix_buffer));
}

DynamicArray::DynamicArray(const std::initializer_list<u8>& list)
    : m_curr_size(list.size()), m_used_size(list.size()) {
    if (m_curr_size > DEFAULT_FIX_SIZE) {
        m_curr_buffer_pointer = new u8[m_curr_size];
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
    }
    m_used_pointer = m_curr_buffer_pointer + m_curr_size;
    u32 i = 0;
    for (auto& a : list) {
        m_curr_buffer_pointer[i++] = a;
    }
}

DynamicArray::DynamicArray(const u8* buf, u32 size)
    : m_curr_size(size), m_used_size(size) {
    if (m_curr_size > DEFAULT_FIX_SIZE) {
        m_curr_buffer_pointer = new u8[m_curr_size];
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
    }
    m_used_pointer = m_curr_buffer_pointer + m_curr_size;
    memcpy(m_curr_buffer_pointer, buf, m_curr_size);
}

DynamicArray::DynamicArray(u32 size, u8 fill)
    : m_curr_size(size), m_used_size(0) {
    if (m_curr_size > DEFAULT_FIX_SIZE) {
        m_curr_buffer_pointer = new u8[m_curr_size];
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
    }
    m_used_pointer = m_curr_buffer_pointer;
    memset(m_curr_buffer_pointer, fill, m_curr_size);
}

DynamicArray::DynamicArray(const DynamicArray& obj) {
    if (obj.m_curr_buffer_pointer != obj.m_fix_buffer) {
        //对象额外开了内存
        m_curr_buffer_pointer = new u8[obj.Capacity()];
        memcpy(m_curr_buffer_pointer, obj.Get(), obj.Size());
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
        memcpy(m_fix_buffer, obj.Get(), obj.Size());
    }
    m_used_pointer = m_curr_buffer_pointer + obj.Size();
    m_curr_size = obj.Capacity();
    m_used_size = obj.Size();
}

DynamicArray::DynamicArray(DynamicArray&& obj) {
    if (obj.m_curr_buffer_pointer != obj.m_fix_buffer) {
        //对象额外开了内存
        m_curr_buffer_pointer = obj.m_curr_buffer_pointer;
        m_used_pointer = obj.m_used_pointer;
        m_curr_size = obj.m_curr_size;
        m_used_size = obj.m_used_size;
        obj.m_curr_buffer_pointer = obj.m_fix_buffer;
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
        memcpy(m_fix_buffer, obj.Get(), obj.Size());
    }
    obj.Reset();
}

DynamicArray::~DynamicArray() {
    Free();
}

void DynamicArray::PushBack(u8 byte) {
    PushBack(&byte, sizeof(byte));
}

void DynamicArray::PushBack(const void* buffer, u32 buffer_len) {
    if (buffer_len == 0) {
        return;
    }
    //判断当前buffer空间是否足够，不够的话size翻倍
    while (true) {
        u32 remain = m_curr_size - m_used_size;
        if (remain < buffer_len) {
            Malloc();
        }
        else {
            break;
        }
    }
    memcpy(m_used_pointer, buffer, buffer_len);
    m_used_pointer += buffer_len;
    m_used_size = m_used_pointer - m_curr_buffer_pointer;
}

void DynamicArray::PushBack(const std::initializer_list<u8>& list) {
    for (auto& a : list) {
        PushBack(a);
    }
}

void DynamicArray::PushBack(const DynamicArray& obj) {
    while (true) {
        u32 remain = m_curr_size - m_used_size;
        if (remain < obj.Size()) {
            Malloc();
        }
        else {
            break;
        }
    }
    memcpy(m_used_pointer, obj.Get(), obj.Size());
    m_used_pointer += obj.Size();
    m_used_size = m_used_pointer - m_curr_buffer_pointer;
}

u8* DynamicArray::Replace(u32 index, u8* buffer, u32 buffer_len) {
    //替换区间越界
    if ((index + buffer_len) > m_curr_size) {
        throw CommonException("数组替换越界");
    }
    memcpy(&m_curr_buffer_pointer[index], buffer, buffer_len);
    return &m_curr_buffer_pointer[index] + buffer_len;
}

void DynamicArray::Reset() {
    Free();
    m_curr_buffer_pointer = m_fix_buffer;
    m_used_pointer = m_curr_buffer_pointer;
    m_curr_size = DEFAULT_FIX_SIZE;
    m_used_size = 0;
}

void DynamicArray::Clear() {
    m_used_pointer = m_curr_buffer_pointer;
    m_used_size = 0;
}

u8* DynamicArray::Get() const {
    return m_curr_buffer_pointer;
}

u32 DynamicArray::Size() const {
    return m_used_size;
}

u32 DynamicArray::Capacity() const {
    return m_curr_size;
}

u32 DynamicArray::Remain() const {
    return m_curr_size - m_used_size;
}

u32 DynamicArray::EndIndex() const {
    return m_used_size - 1;
}

std::string DynamicArray::ToString() const {
    if (m_used_size == 0) {
        return "空";
    }
    else {
        std::string str = HEX2ASC(Get(), Size());
        return std::move(str);
    }
}

void DynamicArray::Malloc() {
    //效仿容器vector，每次申请翻倍增加
    u8* mallco_pointer = new u8[m_curr_size * 2];
    memset(mallco_pointer, 0x00, m_curr_size * 2);
    m_curr_size = m_curr_size * 2;
    //该buffer有历史数据，则拷贝
    if (m_used_pointer != m_curr_buffer_pointer) {
        memcpy(mallco_pointer, m_curr_buffer_pointer, m_used_size);
    }
    Free();
    m_curr_buffer_pointer = mallco_pointer;
    m_used_pointer = m_curr_buffer_pointer + m_used_size;
}

void DynamicArray::Free() {
    if (m_curr_buffer_pointer && m_curr_buffer_pointer != m_fix_buffer) {
        delete[] m_curr_buffer_pointer;
        m_curr_buffer_pointer = m_fix_buffer;
    }
}

u8& DynamicArray::operator[] (u32 index) const {
    if (index >= m_used_size) {
        throw CommonException("数组游标越界");
    }
    return m_curr_buffer_pointer[index];
}

bool DynamicArray::operator==(const DynamicArray& obj) const {
    if (m_used_size != obj.m_used_size) {
        return false;
    }
    if (0 != memcmp(m_curr_buffer_pointer, obj.m_curr_buffer_pointer, m_used_size)) {
        return false;
    }
    return true;
}

DynamicArray& DynamicArray::operator=(const DynamicArray& obj) {
    if (this == &obj) {
        return *this;
    }
    //本对象内容清除
    Reset();
    if (obj.m_curr_buffer_pointer != obj.m_fix_buffer) {
        //对象额外开了内存
        m_curr_buffer_pointer = new u8[obj.Capacity()];
        memcpy(m_curr_buffer_pointer, obj.Get(), obj.Size());
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
        memcpy(m_fix_buffer, obj.Get(), obj.Size());
    }
    m_used_pointer = m_curr_buffer_pointer + obj.Size();
    m_curr_size = obj.Capacity();
    m_used_size = obj.Size();
    return *this;
}

DynamicArray& DynamicArray::operator=(DynamicArray&& obj) {
    if (this == &obj) {
        return *this;
    }
    if (obj.m_curr_buffer_pointer != obj.m_fix_buffer) {
        //对象额外开了内存
        m_curr_buffer_pointer = obj.m_curr_buffer_pointer;
        m_used_pointer = obj.m_used_pointer;
        m_curr_size = obj.m_curr_size;
        m_used_size = obj.m_used_size;
        obj.m_curr_buffer_pointer = obj.m_fix_buffer;
    }
    else {
        m_curr_buffer_pointer = m_fix_buffer;
        memcpy(m_fix_buffer, obj.Get(), obj.Size());
    }
    obj.Reset();
    return *this;
}
