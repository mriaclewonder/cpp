// ThreadPool.cpp: 定义应用程序的入口点。
//

#include "ThreadPool.h"

int main()
{
	int x = 0;
	//ThreadPool::instance().commit([](int &x)
	//	{
	//		x = 20;
	//		std::cout << "res is " << x << std::endl;
	//	}, x );

	//std::cout << "x is " << x << std::endl;

	auto future = ThreadPool::instance().commit([](int& x)
		{
			x = 20;
			std::cout << "res is " << x << std::endl;
		}, std::ref(x));
	future.get();
	std::cout << "x is " << x << std::endl;
	
	return 0;
}
