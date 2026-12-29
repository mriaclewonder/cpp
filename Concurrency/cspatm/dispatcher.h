#ifndef _DISPATCHER_H_
#define _DISPATCHER_H_

#include "message.h"

namespace messaging {
	class close_queue {};

	template<typename PreviousDispatcher, typename Msg, typename Func>
	class TemplateDispatcher;

	class dispatcher {
		template<typename Message, typename Func, typename dispatcher>
		friend class TemplateDispatcher;
	public:
		explicit dispatcher(queue* q) : queue_(q), chained_(false) {}

		dispatcher(dispatcher&& other) : queue_(other.queue_), chained_(other.chained_) {
			other.chained_ = true;
		}

		~dispatcher() noexcept(false)
		{
			if (!chained_) {
				wait_and_dispatch();
			}
		}

		void wait_and_dispatch() 
		{
			for (;;)
			{
				auto msg = queue_->wait_and_pop();
				dispatch(msg);
			}
		}

		bool dispatch(const std::shared_ptr<message_base>& msg)
		{
			if (dynamic_cast<wrapped_message<close_queue>*>(msg.get()))
			{
				throw close_queue();
			}
			return false;
		}

		template<typename Message, typename Func, typename dispatcher>
		TemplateDispatcher<dispatcher, Message, Func> handle(Func&& f, std::string info_msg)
		{
			return TemplateDispatcher<dispatcher, Message, Func>(queue_, this, std::forward<Func>(f), info_msg);
		}

	private:
		dispatcher(const dispatcher&) = delete;
		dispatcher& operator=(const dispatcher&) = delete;

	private:
		queue* queue_;
		bool chained_;

	};

	class sender {
	public:
		sender() : q_(nullptr) {}
		
		explicit sender(queue* q) : q_(q) {}
	
		template<typename Msg>
		void send(const Msg& msg) 
		{
			if (q_) {
				q_->push(msg);
			}
		}

	private:
		queue* q_;
	};

	class receiver {
	public:
		operator sender() {
			return sender(&q_);
		}

		dispatcher wait() {
			return dispatcher(&q_);
		}

	private:
		queue q_;
	};

	template <typename PreviousDispatcher, typename Msg, typename Func>
	class TemplateDispatcher
	{
	public:
		explicit TemplateDispatcher(queue* q, PreviousDispatcher* prev, Func&& f, std::string msg) :
			q_(q), prev_(prev), func_(std::forward<Func>(f)), chained_(false), msg_(msg)
		{
			prev_->chained_ = true;
		}

		TemplateDispatcher(TemplateDispatcher&& other) :
			q_(other.q_), prev_(other.prev_), func_(std::move(other.func_)), chained_(other.chained_), msg_(other.msg_)
		{
			other.chained_ = true;
		}

		template<typename OtherMsg, typename OtherFunc>
		TemplateDispatcher<TemplateDispatcher, OtherMsg, OtherFunc> handle(OtherFunc&& of, std::string info_msg)
		{
			return TemplateDispatcher<TemplateDispatcher, OtherMsg, OtherFunc>(q_, this, std::forward<OtherFunc>(of), info_msg);
		}

		~TemplateDispatcher() noexcept(false)
		{
			if (!chained_)
			{
				wait_and_dispatch();
			}
		}

	private:
		TemplateDispatcher(const TemplateDispatcher&) = delete;
		TemplateDispatcher& operator=(const TemplateDispatcher&) = delete;

		template<typename Dispatcher, typename OtherMsg, typename OtherFunc>
		friend class TemplateDispatcher;

		void wait_and_dispatch() {
			for (;;) {
				auto msg = q_->wait_and_pop();
				if (dispatch(msg)) {
					break;
				}
			}
		}

		bool dispatch(const std::shared_ptr<message_base>& msg)
		{
			if (wrapped_message<Msg>*wrapper = dynamic_cast<wrapped_message<Msg>* >(msg.get()))
			{
				func_(wrapper->contents);
				return true;
			}
			else 
			{
				return prev_->dispatch(msg);
			}
		}
	private:
		queue* q_;
		PreviousDispatcher* prev_;
		Func func_;
		bool chained_;
		std::string msg_;
	};
}

#endif