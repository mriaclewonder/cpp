// csp.h: 标准系统包含文件的包含文件
// 或项目特定的包含文件。

#pragma once

#include <iostream>
#include <mutex>
#include <queue>
// 使用C++实现一个类似于go的channel，采用csp模式解耦合，实现类似的生产者和消费者问题
template <typename T>
class Channel {
public:
	Channel(std::size_t capactity = 0) : capacity_(capactity) {}

	bool send(T value) {
		std::unique_lock<std::mutex> lock(mutex_);
		cv_producer_.wait(lock, [this]() {
			return (capacity_ == 0 && queue_.empty()) || queue_.size() < capacity_ || stop_;
			});
		if (stop_) return false;
		queue_.push(value);
		cv_consumer_.notify_one();
		return true;
	}

	bool receive(T& value) {
		std::unique_lock<std::mutex> lock(mutex_);
		cv_consumer_.wait(lock, [this]() {
			return !queue_.empty() || stop_;
			});
		if (stop_ && queue_.empty()) return false;

		value = std::move(queue_.front());
		queue_.pop();
		cv_producer_.notify_one();
		return true;
	}

	void close() {
		{
			std::unique_lock<std::mutex> lock(mutex_);
			stop_ = true;
		}
		cv_producer_.notify_all();
		cv_consumer_.notify_all();
	}

private:
	std::mutex mutex_;
	std::queue<T> queue_;
	bool stop_ = false;
	std::condition_variable cv_producer_;
	std::condition_variable cv_consumer_;
	std::size_t capacity_;
};

// TODO: 在此处引用程序需要的其他标头。
