/****************************************************************
Copyright(c) 2021-2020 
文件名称:auto_free.h
创建作者:
创建日期:2020/01/01
文件功能:
文件版本:v1.0
****************************************************************/
#ifndef _AUTO_FREE_H_
#define _AUTO_FREE_H_
#include <functional>
#include "system_define.h"

/*
自动释放类，用于资源的自动释放，如果资源是一个指针，则其作用类似于智能指针
同时，他也可以用于信号量，系统锁，句柄等需要成对使用不能忘记释放的场合
*/
class AutoFree {
public:
    explicit AutoFree(std::function<void()> free_behavior);
    explicit AutoFree(std::function<int()> free_behavior);
	~AutoFree();
private:
    DISALLOW_COPY_AND_ASSIGN(AutoFree);
	std::function<void()> m_free_behavior;
};
/*用法示例
example1：离开作用域自动关闭句柄
int main() {
	HANDLE h = CreateFile(...);
	AutoFree auto_free([&] { CloseHandle(h); });
	...
		return 0;
}
example2：离开作用域自动释放信号量
int main() {
	Sem_P(alias);
	AutoFree auto_free([&] { Sem_V(alias); });
	...
		return 0;
}
example2：离开作用域自动释放指针
int main() {
    u8* a = new u8[100];
    AutoFree auto_free([=] { delete[] a; });
    ...
        return 0;
}

example4：人为创建作用域
int main() {
	...
	{
		Sem_P(alias);
		AutoFree auto_free([&] { Sem_V(alias); });
		...
	}
	...
		return 0;
}
*/

#endif
