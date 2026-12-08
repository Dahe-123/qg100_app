/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_bit_map.cpp
创建作者:
创建日期:2020/8/27
文件功能:2021-04-18修改为人眼可见的顺序
文件版本:v1.0
****************************************************************/
#include <string.h>
#include "basic/auto_print.h"
#include "basic/auto_bit_map.h"
#include "basic/auto_exception.h"

BitMap::BitMap()
    : m_array(nullptr), m_bit_size(0), m_byte_size(0), m_malloc_flag(true) {
}

BitMap::BitMap(u32 bit_size, bool fill)
    : m_array(nullptr), m_bit_size(bit_size), m_byte_size(0), m_malloc_flag(true) {
    m_byte_size = (m_bit_size % 8) == 0 ? (m_bit_size / 8) : (m_bit_size / 8 + 1);
    m_array = new u8[m_byte_size];
    if (fill) {
        memset(m_array, 0xFF, m_byte_size);
    }
    else {
        memset(m_array, 0x00, m_byte_size);
    }
}

BitMap::BitMap(u8* bit_arr, u32 bit_size, bool malloc_flag)
    : m_array(nullptr), m_bit_size(bit_size), m_byte_size(0), m_malloc_flag(malloc_flag) {
    m_byte_size = (m_bit_size % 8) == 0 ? (m_bit_size / 8) : (m_bit_size / 8 + 1);
    if (m_malloc_flag) {
        m_array = new u8[m_byte_size];
        memcpy(m_array, bit_arr, m_byte_size);
    }
    else {
        m_array = bit_arr;
    }
}

BitMap::BitMap(const BitMap& obj) {
    m_bit_size = obj.Size();
    m_byte_size = obj.ByteSize();
    m_array = new u8[m_byte_size];
    memcpy(m_array, obj.Get(), m_byte_size);
    m_malloc_flag = true;
}

BitMap::~BitMap() {
    if (m_malloc_flag && m_array) {
        delete[] m_array;
        m_array = nullptr;
    }
}

BitMap::operator u8() {
    return *m_array;
}

u8* BitMap::Get() const {
    return m_array;
}

bool BitMap::operator[](u32 pos) const {
    if (pos > m_bit_size - 1) {
        throw CommonException(0, "pos[%d] overstep [%d]", pos, m_bit_size);
    }
    u8 byte = m_array[pos / 8];
    return (m_array[pos / 8] & (1 << (7 - pos % 8))) != 0;
}

BitMap& BitMap::operator=(const BitMap& obj) {
    if (this == &obj) {
        return *this;
    }
    //如果位图位数相同，直接拷贝内容即可
    if (m_bit_size != obj.Size()) {
        if (m_array) {
            delete[] m_array;
            m_array = nullptr;
        }
        m_malloc_flag = true;
        m_bit_size = obj.Size();
        m_byte_size = obj.ByteSize();
        m_array = new u8[obj.ByteSize()];
    }
    //先把原位图内容清空
    memset(m_array, 0x00, m_byte_size);
    //逐一赋值新位图内容
    for (u32 i = 0; i < obj.Size(); ++i) {
        if (obj.Test(i)) {
            Set(i, true);
        }
        else {
            Set(i, false);
        }
    }
    //LogD("111", "BitMap::operator=%s\n", HEX2ASC(m_array, m_byte_size));
    return *this;
}

BitMap& BitMap::operator&=(const BitMap& obj) {
    u32 min_bit_size = m_bit_size > obj.Size() ? obj.Size() : m_bit_size;
    for (u32 i = 0; i < min_bit_size; ++i) {
        if ((*this)[i] & obj[i]) {
            Set(i, true);
        }
        else {
            Set(i, false);
        }
    }
    return *this;
}

BitMap& BitMap::operator|=(const BitMap& obj) {
    u32 min_bit_size = m_bit_size > obj.Size() ? obj.Size() : m_bit_size;
    for (u32 i = 0; i < min_bit_size; ++i) {
        if ((*this)[i] | obj[i]) {
            Set(i, true);
        }
        else {
            Set(i, false);
        }
    }
    return *this;
}

u32 BitMap::Size() const {
    return m_bit_size;
}

u32 BitMap::ByteSize() const {
    return m_byte_size;
}

s32 BitMap::Count(u32 max_bit_index) const {
    s32 count = 0;
    u32 min_bit_size = m_bit_size > max_bit_index ? max_bit_index : m_bit_size;
    for (u32 i = 0; i < min_bit_size; ++i) {
        if ((*this)[i]) {
            count++;
        }
    }
    return count;
}

bool BitMap::Test(u32 pos) const {
    if (pos > m_bit_size - 1) {
        throw CommonException(0, "pos[%d] overstep [%d]", pos, m_bit_size);
    }
    return (m_array[pos / 8] & (1 << (7 - pos % 8))) != 0;
}

bool BitMap::All() {
    s32 num = Count();
    return (u32)num == m_bit_size ? true : false;
}

BitMap& BitMap::Set() {
    memset(m_array, 0xFF, m_byte_size);
    return *this;
}

BitMap& BitMap::Set(u32 pos, bool value) {
    auto& select_word = m_array[pos / 8];
    const auto bit = 1 << (7 - (pos % 8));
    if (value) {
        select_word |= bit;
    }
    else {
        select_word &= ~bit;
    }
    return *this;
}

BitMap& BitMap::Reset() {
    memset(m_array, 0x00, m_byte_size);
    return *this;
}

BitMap& BitMap::Reset(u32 pos) {
    return Set(pos, false);
}

BitMap& BitMap::Reset(const u8* bit_arr, u32 bit_size) {
    if (m_malloc_flag && m_array) {
        delete[] m_array;
        m_array = nullptr;
    }
    m_malloc_flag = true;
    m_bit_size = bit_size;
    m_byte_size = (m_bit_size % 8) == 0 ? (m_bit_size / 8) : (m_bit_size / 8 + 1);
    m_array = new u8[m_byte_size];
    memset(m_array, 0x00, m_byte_size);
    memcpy(m_array, bit_arr, m_byte_size);
    return *this;
}

BitMap& BitMap::Reset(u32 bit_size, bool fill) {
    u8 byte_size = (bit_size % 8) == 0 ? (bit_size / 8) : (bit_size / 8 + 1);
    if (m_byte_size != byte_size) {
        if (m_malloc_flag && m_array) {
            delete[] m_array;
            m_array = nullptr;
        }
        m_malloc_flag = true;
        m_bit_size = bit_size;
        m_byte_size = byte_size;
        m_array = new u8[m_byte_size];
    }
    else {
        m_bit_size = bit_size;
    }

    memset(m_array, 0x00, m_byte_size);
    if (fill == true) {
        for (u32 i = 0; i < m_bit_size; ++i) {
            Set(i, fill);
        }
    }
    return *this;
}

BitMap& BitMap::Filp() {
    for (u32 i = 0; i < m_byte_size; ++i) {
        m_array[i] = ~m_array[i];
    }
    return *this;
}

BitMap& BitMap::Filp(u32 pos) {
    m_array[pos / 8] ^= 1 << (7 - pos % 8);
    return *this;
}

BitMap& BitMap::Filter(u32 reserved_bits) {
    if (reserved_bits < m_bit_size) {
        m_bit_size = reserved_bits;
        m_byte_size = (m_bit_size % 8) == 0 ? (m_bit_size / 8) : (m_bit_size / 8 + 1);
    }
    return *this;
}

std::string BitMap::ToString(u32 max_bit_index) {
    std::string str;
    u32 min_bit_size = m_bit_size > max_bit_index ? max_bit_index : m_bit_size;
    for (u32 i = 0; i < min_bit_size; ++i) {
        if (Test(i) > 0) {
            str += "1 ";
        }
        else {
            str += "0 ";
        }
        if ((((i + 1) % 8) == 0) && ((i + 1) != min_bit_size)) {
            str += ", ";
        }
    }
    return str;
}

void BitMap::InvalidBitFill(bool fill /*= false*/) {
    u32 invalid_bit_index = m_byte_size * 8 - m_bit_size;
    for (u8 i = (m_byte_size * 8 - invalid_bit_index); i < m_byte_size * 8; ++i) {
        if (fill) {
            Set(i, true);
        }
        else {
            Set(i, false);
        }
    }
}

#if 0
s32 BitMap::Get2BitValue(u32 n, u8& value) {
    if (n > m_bit_size / 2) {
        return -1;
    }
    value = 0;
    if (Test(n * 2 - 1)) {
        value += 1;
    }
    if (Test(n * 2 - 2)) {
        value += 2;
    }
    return 0;
}

s32 BitMap::Set2BitValue(u32 n, u8 value) {
    if (n > m_bit_size / 2) {
        return -1;
    }
    Set(n * 2 - 2, value & 0x02);
    Set(n * 2 - 1, value & 0x01);
    return 0;
}
#endif
