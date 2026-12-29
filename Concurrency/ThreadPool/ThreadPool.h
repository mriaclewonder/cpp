// ThreadPool.h: 标准系统包含文件的包含文件
// 或项目特定的包含文件。

#pragma once

#include <iostream>
#include <mutex>
#include <vector>
#include <queue>
#include <functional>
#include <future>

class ThreadPool {
public:
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	~ThreadPool() {
		stop();
	}

	static ThreadPool& instance() {
		static ThreadPool instance;
		return instance;
	}

	using Task = std::function<void()>;

	template<typename F, typename... Args>
	auto commit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
		using RetType = decltype(f(args...));
		if (stop_.load()) {
			return std::future<RetType>();
		}

		auto task = std::make_shared<std::packaged_task<RetType()>>(
				std::bind(std::forward<F>(f), std::forward<Args>(args)...));

		std::future<RetType> ret = task->get_future();
		
		{
			std::unique_lock<std::mutex> lock(mutex_);
			tasks_.emplace([task]() { (*task)(); });
		}
		
		cond_var_.notify_one();
		return ret;
	}

	int idleThreadCount() {
		return thread_num_;
	}

private:
	ThreadPool(int num = 5) : stop_(false) {
		if (num < 1) {
			thread_num_ = 1;
		}
		else {
			thread_num_ = num;
		}
		start();
	}

	void start() {
		for (int i = 0; i < thread_num_; ++i) {
			pool_.emplace_back([this]() {
				while (!this->stop_.load()) {
					Task task;
					{
						std::unique_lock<std::mutex> lock(mutex_);
						cond_var_.wait(lock, [this]() {
							return stop_.load() || !tasks_.empty();
						});

						if (tasks_.empty()) {
							return;
						}

						task = std::move(tasks_.front());
						tasks_.pop();
					}
					thread_num_--;
					task();
					thread_num_++;
				}
			});
		}
	}

	void stop() {
		stop_.store(true);
		cond_var_.notify_all();
		for (auto& t : pool_) {
			if (t.joinable()) {
				t.join();
			}
		}
	}

private:
	std::mutex mutex_;
	std::vector<std::thread> pool_;
	std::atomic_bool stop_;
	std::atomic_int thread_num_;
	std::queue<Task> tasks_;
	std::condition_variable cond_var_;
};


// TODO: 在此处引用程序需要的其他标头。
