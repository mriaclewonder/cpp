// Concurrency.cpp: 定义应用程序的入口点。
//

#include "Concurrency.h"

namespace {
    void test_quick_sort() {
        int num_arr[] = { 5, 3, 7, 6, 4, 1, 0, 2, 9, 10, 8 };
        int length = sizeof(num_arr) / sizeof(int);
        quick_sort(num_arr, 0, length - 1);
        std::cout << "sorted result is ";
        for (int i = 0; i < length; i++) {
            std::cout << " " << num_arr[i];
        }
        std::cout << std::endl;
    }

    void test_sequential_quick() {
        std::list<int> numlists = { 6,1,0,7,5,2,9,-1 };
        auto sort_result = sequential_quick_sort(numlists);
        std::cout << "sorted result is ";
        for (auto iter = sort_result.begin(); iter != sort_result.end(); iter++) {
            std::cout << " " << (*iter);
        }
        std::cout << std::endl;
    }

    void test_parallel_quick() {
        std::list<int> numlists = { 6,1,0,7,5,2,9,-1 };
        auto sort_result = parallel_quick_sort(numlists);
        std::cout << "sorted result is ";
        for (auto iter = sort_result.begin(); iter != sort_result.end(); iter++) {
            std::cout << " " << (*iter);
        }
        std::cout << std::endl;
    }

    void test_thread_pool_sort() {
        std::list<int> numlists = { 6,1,0,7,5,2,9,-1 };
        auto sort_result = thread_pool_quick_sort(numlists);
        std::cout << "sorted result is ";
        for (auto iter = sort_result.begin(); iter != sort_result.end(); iter++) {
            std::cout << " " << (*iter);
        }
        std::cout << std::endl;
    }
}

int main()
{
    //test_quick_sort();
    //test_sequential_quick();
    //test_parallel_quick();
    test_thread_pool_sort();
	return 0;
}
