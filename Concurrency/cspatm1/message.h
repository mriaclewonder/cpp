#ifndef _MESSAGE_H
#define _MESSAGE_H

#include <mutex>
#include <memory>
#include <condition_variable>
#include <queue>
#include <string>

namespace messaging
{
	struct message_base
	{
		virtual ~message_base() {}
	};

	template <typename Msg>
	struct wrapped_message : public message_base
	{
		Msg contents;
		explicit wrapped_message(const Msg& cont) : contents(cont) {}
	};

	class queue
	{
	public:
		template<typename T>
		void push(const T& msg) 
		{
			std::lock_guard<std::mutex> lock(mutex_);
			queue_.push(std::make_shared<wrapped_message<T>>(msg));
			cond_var_.notify_all();
		}

		std::shared_ptr<message_base> wait_and_pop()
		{
			std::unique_lock<std::mutex> lock(mutex_);
			cond_var_.wait(lock, [&]() { return !queue_.empty(); });
			std::shared_ptr<message_base> res = queue_.front();
			queue_.pop();
			return res;
		}

	private:
		std::mutex mutex_;
		std::condition_variable cond_var_;
		std::queue<std::shared_ptr<message_base>> queue_;
	};
}


#endif // !_MESSAGE_H
