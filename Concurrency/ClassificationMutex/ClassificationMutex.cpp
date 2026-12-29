// ClassificationMutex.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include <mutex>
#include <shared_mutex>
#include <map>

namespace {
	std::mutex _mutex;
	int shared_data = 1;
	// use unique_lock manual lock
	static void test_unique_manual_lock() {
		std::unique_lock<std::mutex> lock(_mutex);
		std::cout << "lock success\n";
		shared_data++;
		lock.unlock();
	}

	// use unique_lock owns_lock judement whether own lock
	static void test_unique_lock_owns_lock() {
		std::unique_lock<std::mutex> lock(_mutex);

		if (lock.owns_lock()) {
			std::cout << "own lock\n";
		}

		lock.unlock();

		if (!lock.owns_lock()) {
			std::cout << "not own lock\n";
		}
	}

	// defer lock
	static void test_defer_lock() {
		std::unique_lock<std::mutex> lock(_mutex, std::defer_lock);

		lock.lock(); // defer lock

		lock.unlock();
	}

	static void test_own_defer_lock() {
		std::unique_lock<std::mutex> lock(_mutex);
		if (lock.owns_lock()) {
			std::cout << "Main thread own lock\n";
		}

		std::thread t([]() {
			std::unique_lock<std::mutex> lock(_mutex, std::defer_lock);
			if (lock.owns_lock()) {
				std::cout << "Son thread own lock\n";
			}
			lock.lock();

			if (lock.owns_lock()) {
				std::cout << "Son thread own lock\n";
			}

			lock.unlock();
			});
		t.join();
	}

	// use adopt_lock
	static void test_adopt_lock() {
		_mutex.lock();
		std::unique_lock<std::mutex> lock(_mutex, std::adopt_lock);
		if (lock.owns_lock()) {
			std::cout << "owns lock" << std::endl;
		}
		else {
			std::cout << "not owns lock" << std::endl;
		}
		lock.unlock();
	}

	// use swap
	int a = 10;
	int b = 9;
	std::mutex mtx1;
	std::mutex mtx2;
	static void safe_swap() {
		std::lock(mtx1, mtx2);
		std::unique_lock<std::mutex> lock1(mtx1, std::adopt_lock);
		std::unique_lock<std::mutex> lock2(mtx2, std::adopt_lock);
		std::swap(a, b);
	}

	static void safe_swap2() {
		std::unique_lock<std::mutex> lock1(mtx1, std::defer_lock);
		std::unique_lock<std::mutex> lock2(mtx2, std::defer_lock);
		std::lock(lock1, lock2);
		std::swap(a, b);
	}

	static void test_safe_swap() {
		std::thread t1(safe_swap);
		std::thread t2(safe_swap2);
		t1.join();
		t2.join();

		std::cout << "a " << a << " b " << b << "\n";
	}

	static std::unique_lock<std::mutex> get_lock() {
		std::unique_lock<std::mutex> lock(_mutex);
		shared_data++;
		return lock;
	}

	static void test_return_lock() {
		std::unique_lock<std::mutex> lock(get_lock());
		shared_data++;

		std::cout << "shared data " << shared_data;
	}

	static void test_precision_lock() {
		std::unique_lock<std::mutex> lock(_mutex);
		shared_data++;
		lock.unlock();
		std::this_thread::sleep_for(std::chrono::seconds(1));
		lock.lock();
		shared_data++;
	}

	class DANService {
	public:
		DANService() {}

		std::string queryDNS(std::string& name) const {
			std::shared_lock<std::shared_mutex> lock(_mutex);
			auto iter = _dns_info.find(name);
			if (iter != _dns_info.end()) {
				return iter->second;
			}

			return "";
		}

		void addDNS(std::string dnsname, std::string dnsentry) {
			std::lock_guard<std::shared_mutex> lock(_mutex);
			_dns_info[dnsname] = dnsentry;
		}

	private:
		std::map<std::string, std::string> _dns_info;
		mutable std::shared_mutex _mutex;
	};

	class RecursiveDemo {
	public:
		RecursiveDemo() {}
		bool QueryStudent(std::string name) {
			std::lock_guard<std::recursive_mutex>  recursive_lock(_recursive_mtx);
			auto iter_find = _students_info.find(name);
			if (iter_find == _students_info.end()) {
				return false;
			}

			return true;
		}

		void AddScore(std::string name, int score) {
			std::lock_guard<std::recursive_mutex>  recursive_lock(_recursive_mtx);
			if (!QueryStudent(name)) {
				_students_info.insert(std::make_pair(name, score));
				return;
			}

			_students_info[name] = _students_info[name] + score;
		}

		void AddScoreAtomic(std::string name, int score) {
			std::lock_guard<std::recursive_mutex>  recursive_lock(_recursive_mtx);
			auto iter_find = _students_info.find(name);
			if (iter_find == _students_info.end()) {
				_students_info.insert(std::make_pair(name, score));
				return;
			}

			_students_info[name] = _students_info[name] + score;
			return;
		}
	private:

		std::map<std::string, int> _students_info;
		std::recursive_mutex   _recursive_mtx;
	};
}

int main()
{
	//test_unique_manual_lock();
	//test_unique_lock_owns_lock();

	//test_own_defer_lock();
	//test_adopt_lock();
	//test_safe_swap();
	//test_return_lock();
}
