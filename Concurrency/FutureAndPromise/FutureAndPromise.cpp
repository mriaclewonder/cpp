#include "FutureAndPromise.h"

#include <thread>
#include <future>

namespace {
	std::string myFunc(std::string query) {
		std::this_thread::sleep_for(std::chrono::seconds(3));
		std::cout << "slepp 3s\n";
		return "Data " + query;
	}

	void test_async_launch_async() {
		std::future<std::string> res = std::async(std::launch::async, myFunc, "Alice");
		std::cout << "doing something..\n";
		std::cout << res.get() << std::endl;
	}

	void test_async_launch_deffered() {
		std::future<std::string> res = std::async(std::launch::deferred, myFunc, "Hook");
		std::cout << "doing something..\n";
		std::cout << res.get() << std::endl;
	}
}

int main()
{
	//test_async_launch_async();
	//test_async_launch_deffered();
	return 0;
}
