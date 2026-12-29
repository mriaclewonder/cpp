// ThreadSafequeue.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include <mutex>
#include <queue>

namespace {
	// 两个线程交替打印1，2
	std::mutex _mutex;
	int num = 1;

	// 不是很好，线程在睡眠，CPU在空转
	static void test_print_one_two() {
		std::thread t1([]() {
			while (1) {
				{
					std::lock_guard<std::mutex> lock(_mutex);
					if (num == 1) {
						std::cout << "thread 1 print...\n";
						num++;
						continue;
					}
				}
				std::this_thread::sleep_for(std::chrono::microseconds(500));
			}
			});

		std::thread t2([]() {
			while (1)
			{
				{
					std::lock_guard<std::mutex> lock(_mutex);
					if (num == 2) {
						std::cout << "thread 2 print...\n";
						num--;
						continue;
					}
				}
				std::this_thread::sleep_for(std::chrono::microseconds(500));
			}
			});
		t1.join();
		t2.join();
	}

	std::condition_variable _cond1;
	std::condition_variable _cond2;

	static void test_condition_variable() {
		std::thread t1([]()
			{
				while (1) {
					std::unique_lock<std::mutex> lock(_mutex);
					_cond1.wait(lock, []() {
						return num == 1;
						});

					num++;
					std::cout << "thread 1 print...\n";
					_cond2.notify_one();
				}
			});

		std::thread t2([]()
			{
				while (1) {
					std::unique_lock<std::mutex> lock(_mutex);
					_cond2.wait(lock, []() {
						return num == 2;
						});

					num--;
					std::cout << "thread 2 print...\n";
					_cond1.notify_one();
				}
			});
		t1.join();
		t2.join();
	}

	// 实现线程安全队列
	template <typename T>
	class threadsafe_queue {
	public:
		threadsafe_queue() {}

		threadsafe_queue(const threadsafe_queue& other) {
			std::lock_guard<std::mutex> lock(other._mutex);
			_queue = other._queue;
		}

		void push(T new_value) {
			std::lock_guard<std::mutex> lock(_mutex);
			_queue.push(new_value);
			_data_cond.notify_one();
		}

		void wait_and_pop(T& value) {
			std::unique_lock<std::mutex> lock(_mutex);
			_data_cond.wait(lock, [this]() {
				return !_queue.empty();
				});

			value = _queue.front();
			_queue.pop();
		}

		std::shared_ptr<T> wait_and_pop() {
			std::unique_lock<std::mutex> lock(_mutex);
			_data_cond.wait(lock, [this]() {
				return !_queue.empty();
				});
			std::shared_ptr<T> value(std::make_shared<T>(_queue.front()));
			_queue.pop();
			return value;
		}

		bool try_pop(T& value) {
			std::lock_guard<std::mutex> lock(_mutex);
			if (_queue.empty()) {
				return false;
			}
			value = _queue.front();
			_queue.pop();
			return true;
		}

		std::shared_ptr<T> try_pop()
		{
			std::lock_guard<std::mutex> lk(_mutex);
			if (_queue.empty())
				return std::shared_ptr<T>();
			std::shared_ptr<T> res(std::make_shared<T>(_queue.front()));
			_queue.pop();
			return res;
		}

		bool empty() const {
			std::lock_guard<std::mutex> lock(_mutex);
			return _queue.empty();
		}

	private:
		mutable std::mutex _mutex;
		std::condition_variable _data_cond;
		std::queue<T> _queue;
	};

	static void test_safe_queue() {
		threadsafe_queue<int> safe_queue;
		std::mutex mtx_printf;
		std::thread producer([&]() {
			for (int i = 0; ; i++) {
				safe_queue.push(i);
				{
					std::lock_guard<std::mutex> printlk(mtx_printf);
					std::cout << "producer push data is " << i << std::endl;
				}

				std::this_thread::sleep_for(std::chrono::milliseconds(200));
			}
			});


		std::thread consumer1(
			[&]() {
				for (;;) {
					auto data = safe_queue.wait_and_pop();
					{
						std::lock_guard<std::mutex> printlk(mtx_printf);
						std::cout << "consumer1 wait and pop data is " << *data << std::endl;
					}

					std::this_thread::sleep_for(std::chrono::milliseconds(500));
				}
			}
		);

		std::thread consumer2(
			[&]() {
				for (;;) {
					auto data = safe_queue.try_pop();
					if (data != nullptr) {
						{
							std::lock_guard<std::mutex> printlk(mtx_printf);
							std::cout << "consumer2 try_pop data is " << *data << std::endl;
						}

					}

					std::this_thread::sleep_for(std::chrono::milliseconds(500));
				}
			}
		);

		producer.join();
		consumer1.join();
		consumer2.join();

	}

}

int main()
{
	//test_print_one_two();

	//test_condition_variable();

	test_safe_queue();
}