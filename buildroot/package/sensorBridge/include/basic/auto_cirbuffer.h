/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_cirbuffer.h
创建作者:
创建日期:2020/01/01
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_CIRBUFFER_H_
#define _AUTO_CIRBUFFER_H_
#include <mutex>
#include "system_define.h"
#include "auto_exception.h"
#include "auto_mutex.h"

template<typename T>
class CirBuffer {
public:
    typedef struct _tagCycleFifo {
        u32 fifo_size;
        u32 head;
        u32 tail;
        T* buf_pointer;
    } CycleFifo;

    CirBuffer(u32 size);
    ~CirBuffer();
    /********************************************************************
    * 函数名:GetSurplusLen
    * 输　入:
    * 输　出:
    * 返  回:获得缓冲区剩余空间数
    * 功  能:获得缓冲区剩余空间数
    ********************************************************************/
    u32 GetSurplusLen();
    /********************************************************************
    * 函数名:GetUsedLen
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:获得已使用的空间数
    ********************************************************************/
    u32 GetUsedLen();
    /********************************************************************
    * 函数名:Write
    * 输　入:buf：缓冲区
    *       size：写入字节数
    * 输　出:
    * 返  回:<0:失败 =0:成功
    * 功  能:向缓冲写入数据，写入之前请GetSurplusLen检查剩余空间是否满足写入大小
    ********************************************************************/
    s32 Write(const T* buf, u32 size);
    /********************************************************************
    * 函数名:Read
    * 输　入:buf：缓冲区
    *       size：读出最大个数
    * 输　出:
    * 返  回:<0:失败 >=0:读出T的个数
    * 功  能:从缓冲区读取数据
    ********************************************************************/
    s32 Read(T* buf, u32 size);
    /********************************************************************
    * 函数名:Size
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:读出缓冲区当前开辟的大小
    ********************************************************************/
    u32 Size();
    /********************************************************************
    * 函数名:Front
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:返回循环缓冲第一个元素
    ********************************************************************/
    T& Front();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:
    ********************************************************************/
    s32 Remove(u32 size);
    /********************************************************************
    * 函数名:PopFront
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:弹出第一个元素，相当于读走第一个元素
    ********************************************************************/
    void PopFront();
    /********************************************************************
    * 函数名:[]重载
    * 输　入:index 游标
    * 输　出:
    * 返  回:
    * 功  能:游标方式便利循环缓冲里的成员（不会对读写指针造成影响）
    ********************************************************************/
    T& operator[](u32 index);
    /********************************************************************
    * 函数名:At
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:返回从读指针开始index位置的元素引用（不会对读写指针造成影响）
    ********************************************************************/
    T& At(u32 index);
    /********************************************************************
    * 函数名:Next
    * 输　入:
    * 输　出:
    * 返  回:下一个即将写入的游标
    * 功  能:下一个即将写入的游标
    ********************************************************************/
    u32 Next();
    /********************************************************************
    * 函数名:
    * 输　入:
    * 输　出:
    * 返  回:
    * 功  能:复位缓冲区，置为初始状态
    ********************************************************************/
    s32 Reset();
private:
    CycleFifo m_fifo;
    T* m_buffer;
    MutexLock m_lock;
};

template<typename T>
CirBuffer<T>::CirBuffer(u32 size)
    : m_buffer(nullptr) {
    m_buffer = new T[size];
    m_fifo.buf_pointer = m_buffer;
    m_fifo.fifo_size = size;
    m_fifo.head = 0;
    m_fifo.tail = 0;
}

template<typename T>
CirBuffer<T>::~CirBuffer() {
    delete[] m_buffer;
    m_buffer = nullptr;
}

template<typename T>
u32 CirBuffer<T>::GetSurplusLen() {
    u32 len = 0;
    MutexGuard lock(m_lock);
    if (m_fifo.tail > m_fifo.head) {
        len = m_fifo.fifo_size - (m_fifo.tail - m_fifo.head);
    }
    else if (m_fifo.head > m_fifo.tail) {
        len = m_fifo.head - m_fifo.tail - 1;
    }
    else {
        len = m_fifo.fifo_size - 1;
    }
    return len;
}

template<typename T>
u32 CirBuffer<T>::GetUsedLen() {
    MutexGuard lock(m_lock);
    u32 size = Size();
    s32 surplus = GetSurplusLen();
    return size - surplus;
}

template<typename T>
s32 CirBuffer<T>::Write(const T* buf, u32 size) {
    MutexGuard lock(m_lock);
    if (m_fifo.buf_pointer == nullptr || m_fifo.fifo_size == 0) {
        return -1;
    }
    u32 next;
    for (u32 i = 0; i < size; i++) {
        next = m_fifo.tail + 1;
        if (next >= m_fifo.fifo_size) {
            next = 0;
        }
        if (next == m_fifo.head) {
            return -1;
        }
        m_fifo.buf_pointer[m_fifo.tail] = buf[i];
        m_fifo.tail = next;
    }
    return 0;
}

template<typename T>
s32 CirBuffer<T>::Read(T* buf, u32 size) {
    MutexGuard lock(m_lock);
    if (m_fifo.buf_pointer == nullptr || m_fifo.fifo_size == 0) {
        return -1;
    }
    u32 i = 0;
    for (; i < size; i++) {
        if (m_fifo.head == m_fifo.tail) {
            break;
        }
        buf[i] = m_fifo.buf_pointer[m_fifo.head];
        m_fifo.head++;
        m_fifo.head %= m_fifo.fifo_size;
    }
    return i;
}

template<typename T>
u32 CirBuffer<T>::Size() {
    MutexGuard lock(m_lock);
    return m_fifo.fifo_size;
}

template<typename T>
T& CirBuffer<T>::Front() {
    MutexGuard lock(m_lock);
    return m_buffer[m_fifo.head];
}

template<typename T>
s32 CirBuffer<T>::Remove(u32 size) {
    MutexGuard lock(m_lock);
    if (m_fifo.buf_pointer == nullptr || m_fifo.fifo_size == 0) {
        return -1;
    }
    u32 i = 0;
    for (; i < size; i++) {
        if (m_fifo.head == m_fifo.tail) {
            break;
        }
        m_fifo.head++;
        m_fifo.head %= m_fifo.fifo_size;
    }
    return i;
}

template<typename T>
void CirBuffer<T>::PopFront() {
    T temp;
    Read(&temp, 1);
}

template<typename T>
T& CirBuffer<T>::operator[](u32 index) {
    MutexGuard lock(m_lock);
    if (index > m_fifo.fifo_size - 1) {
        throw CommonException("循环缓冲游标越界");
    }
    return m_buffer[index];
}

template<typename T>
T& CirBuffer<T>::At(u32 index) {
    MutexGuard lock(m_lock);
    if (m_fifo.buf_pointer == nullptr || m_fifo.fifo_size == 0) {
        throw CommonException("循环缓冲尚未建立");
    }

    u32 cursor = m_fifo.head;
    for (u32 i = 0; i < index; ++i) {
        if (cursor == m_fifo.tail) {
            throw CommonException(0, "at[%d] cursor[%d] 已经越界, head[%d], tail[%d] ", index, cursor, m_fifo.head, m_fifo.tail);
        }
        cursor++;
        cursor %= m_fifo.fifo_size;
    }
    return m_fifo.buf_pointer[cursor];
}

template<typename T>
u32 CirBuffer<T>::Next() {
    MutexGuard lock(m_lock);
    return m_fifo.tail;
}

template<typename T>
s32 CirBuffer<T>::Reset() {
    MutexGuard lock(m_lock);
    m_fifo.buf_pointer = m_buffer;
    m_fifo.head = 0;
    m_fifo.tail = 0;
}

#endif