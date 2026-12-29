// csp.cpp: 定义应用程序的入口点。
//

#include "csp.h"

int main()
{
	Channel<int> ch;
	std::thread producer([&]() {
		for (int i = 0; i < 5; ++i) {
			ch.send(i);
			std::cout << "Sent: " << i << std::endl;
		}
		ch.close();
		});

	std::thread consumer([&]() {
		int val;
		while (ch.receive(val)) {
			std::cout << "Received: " << val << std::endl;
		}
		});
	
	producer.join();
	consumer.join();

	return 0;
}
