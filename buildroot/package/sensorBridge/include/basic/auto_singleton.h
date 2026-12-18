/****************************************************************
Copyright(c) 2021-2020 
文件名称:   auto_singleton.h
创建作者:   
创建日期:   2019/12/30
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_SINGLETON_H_
#define _AUTO_SINGLETON_H_
#include <mutex>
#include "system_define.h"

//为类对象实现单例模式
template<typename T>
class Singleton {
public:
    template<typename...Args>
    static T* Instance(Args&& ... args) {
        std::call_once(Singleton<T>::m_once, [&]() {
            m_instance = new T(std::forward<Args>(args)...);
        });
        return m_instance;
    };

private:
    Singleton() = delete;
    ~Singleton() {
        delete Singleton<T>::m_instance;
        Singleton<T>::m_instance = nullptr;
    }
    Singleton(const Singleton& o) = delete;
    Singleton& operator=(const Singleton& o) = delete;

    static std::once_flag m_once;
    static T* m_instance;
};

template<typename T>
std::once_flag Singleton<T>::m_once;

template<typename T>
T* Singleton<T>::m_instance = nullptr;


/*示例，创建一个Foo类的单例
FOO* foo = Singleton<Foo>::Instance();
*/





#endif