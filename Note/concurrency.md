# Actor和CSP
Actor 模式的核心是：
- 每个 actor 拥有自己的状态和消息队列（mailbox）。
- 外部只能通过消息与 actor 交互，不能直接访问它的内部状态。
- actor 每次只处理一条消息，消息处理按顺序进行，因此它内部的状态不需要加锁。
- 消息投递通常是非阻塞的，发送方不会等待接收方处理完。
- actor 和线程不必一一对应；一个线程可以调度多个 actor，常见实现用一个线程池配合少量工作线程。

CSP 的核心是：
- 线程或协程之间不直接共享可变状态，只通过通道传递消息。
- 发送方把消息写入通道，接收方从通道读取消息；通道自身负责同步和缓冲。
- 通道可以是同步的（无缓冲，发送和接收需要同时就绪），也可以是异步的（有缓冲，发送方可先写入）。
- 一个线程可以同时使用多个通道，也可以用 `select` 之类的机制在多个通道上等待。
- 只有所有线程共用一个全局唯一通道，才属于一种特殊用法；这时它更接近共享任务队列或工作队列。

actor模式 是actor和actor互相通信。csp模式是 进程或线程之间通过channel通信
核心区别：**Actor 模式下，通信目标是 Actor；CSP 模式下，通信目标是 Channel。**

```text
Actor：A.send(B, msg) -> B 的邮箱 -> B 处理
CSP：  P 通过 ch.send(msg) 发送 -> ch -> Q 通过 ch.receive(msg) 接收
```

- **Actor**：每个 Actor 有私有邮箱，其他 Actor 按地址或身份把消息投递给它；A 和 B 直接通信，邮箱只有 B 消费。
- **CSP**：进程、线程或协程通过共享的 Channel 通信；发送方和接收方互相不需要知道对方身份，一个 Channel 可以有多个发送者和多个接收者。
- **同步性**：Actor 通常异步投递；CSP 无缓冲 Channel 是同步会合，有缓冲 Channel 才允许发送方提前返回。
- **映射关系**：把每个 Actor 配一个专属 Channel，并规定只能由该 Actor 接收，可以近似实现 Actor 邮箱；Actor 还额外包含生命周期、监督、重启等概念。
## c++风格的csp

```c++
#pragma once

#include <iostream>
#include <mutex>
#include <queue>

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
```