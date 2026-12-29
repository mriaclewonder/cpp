#include <iostream>
#include <mutex>

std::mutex mtx1;
std::mutex mtx2;

int m1 = 0;
int m2 = 1;

static void dead_lock1() {
    while (true) {
        std::cout << "dead lock 1 begin...\n";
        mtx1.lock();
        m1 = 1024;
        mtx2.lock();
        m2 = 2048;
        mtx2.unlock();
        mtx1.unlock();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        std::cout << "dead lock 1 end...\n";
    }
}

static void dead_lock2() {
    while (true) {
        std::cout << "dead lock 2 begin...\n";
        mtx2.lock();
        m2 = 2048;
        mtx1.lock();
        m1 = 1024;
        mtx1.unlock();
        mtx2.unlock();
        std::this_thread::sleep_for(std::chrono::seconds(1));
        std::cout << "dead lock 2 end...\n";
    }
}

static void test_dead_lock() {
    std::thread t1(dead_lock1);
    std::thread t2(dead_lock2);

    t1.join();
    t2.join();
}

static void atomic_lock1() {
    std::cout << "lock1 begin lock...\n";
    mtx1.lock();
    m1 = 1024;
    mtx1.unlock();
    std::cout << "lock1 end lock...\n";
}

static void atomic_lock2() {
    std::cout << "lock2 begin lock...\n";
    mtx2.lock();
    m2 = 2048;
    mtx2.unlock();
    std::cout << "lock2 end lock...\n";
}

static void safe_lock1() {
    while (true) {
        atomic_lock1();
        atomic_lock2();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

static void safe_lock2() {
    while (true) {
        atomic_lock2();
        atomic_lock1();
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

static void test_safe_lock() {
    std::thread t1(safe_lock1);
    std::thread t2(safe_lock2);

    t1.join();
    t2.join();
}

class som_big_object {
public:
    som_big_object(int data) : _data(data) {}

    som_big_object(const som_big_object& other) : _data(other._data) {}

    som_big_object& operator=(const som_big_object& other) {
        if (this == &other) {
            return *this;
        }
        _data = other._data;
        return *this;
    }

    // operator<< 只能写成非成员函数，而非成员函数要读私有成员 _data，就只能靠 friend 授权
    friend std::ostream& operator<<(std::ostream& os, const som_big_object& obj) {
        os << obj._data;
        return os;
    }

    friend void swap(som_big_object& obj1, som_big_object& obj2) {
        som_big_object temp = std::move(obj1);
        obj1 = std::move(obj2);
        obj2 = std::move(temp);
    }

private:
    int _data;
};

class big_object_mgr {
public:
    big_object_mgr(int data) : _obj(data) {}

    void printInfo() const{
        std::cout << "current obj data is " << _obj << std::endl;
    }

    friend void danger_swap(big_object_mgr& objm1, big_object_mgr& objm2);

    friend void safe_swap(big_object_mgr& objm1, big_object_mgr& objm2);

    friend void safe_swap_scope(big_object_mgr& objm1, big_object_mgr& objm2);

private:
    std::mutex _mutex;
    som_big_object _obj;
};

void danger_swap(big_object_mgr& objm1, big_object_mgr& objm2) {
    std::cout << "thread [ " << std::this_thread::get_id() << " ] begin" << std::endl;
    if (&objm1 == &objm2) {
        return;
    }

    std::lock_guard<std::mutex> lock1(objm1._mutex);
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::lock_guard<std::mutex> lock2(objm2._mutex);
    swap(objm1._obj, objm2._obj);
    std::cout << "thread [ " << std::this_thread::get_id() << " ] end" << std::endl;
}

static void test_danger_swap() {
    big_object_mgr b1(1);
    big_object_mgr b2(2);

    std::thread t1(danger_swap, std::ref(b1), std::ref(b2));
    std::thread t2(danger_swap, std::ref(b2), std::ref(b1));

    t1.join();
    t2.join();

    b1.printInfo();
    b2.printInfo();
}

void safe_swap(big_object_mgr& objm1, big_object_mgr& objm2) {
    std::cout << "thread [ " << std::this_thread::get_id() << " ] begin" << std::endl;
    if (&objm1 == &objm2) {
        return;
    }

    // std::adopt_lock 先当与不管锁的开始，只管锁的释放
    std::lock(objm1._mutex, objm2._mutex);
    std::lock_guard<std::mutex> lock1(objm1._mutex, std::adopt_lock);

    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::lock_guard<std::mutex> lock2(objm2._mutex, std::adopt_lock);
    swap(objm1._obj, objm2._obj);
    std::cout << "thread [ " << std::this_thread::get_id() << " ] end" << std::endl;
}

static void test_safe_swap() {
    big_object_mgr b1(1);
    big_object_mgr b2(2);

    std::thread t1(safe_swap, std::ref(b1), std::ref(b2));
    std::thread t2(safe_swap, std::ref(b2), std::ref(b1));

    t1.join();
    t2.join();

    b1.printInfo();
    b2.printInfo();
}

void safe_swap_scope(big_object_mgr& objm1, big_object_mgr& objm2) {
    std::cout << "thread [ " << std::this_thread::get_id() << " ] begin" << std::endl;
    if (&objm1 == &objm2) {
        return;
    }

    // c++17简化
    std::scoped_lock lock(objm1._mutex, objm2._mutex);
    swap(objm1._obj, objm2._obj);
    std::cout << "thread [ " << std::this_thread::get_id() << " ] end" << std::endl;
}

static void test_safe_swap_scope() {
    big_object_mgr b1(1);
    big_object_mgr b2(2);

    std::thread t1(safe_swap_scope, std::ref(b1), std::ref(b2));
    std::thread t2(safe_swap_scope, std::ref(b2), std::ref(b1));

    t1.join();
    t2.join();

    b1.printInfo();
    b2.printInfo();
}

// 层级锁 为了预防死锁
class hierarchical_mutex {
public:
    explicit hierarchical_mutex(unsigned long value)
        :_cur_hierarchical_value(value), _pre_hierarchical_value(0) {
    }

    hierarchical_mutex(const hierarchical_mutex& other) = delete;

    hierarchical_mutex& operator=(const hierarchical_mutex& other) = delete;

    void lock() {
        check_for_hierarchy_violation();
        _internal_mutex.lock();
        update_hierarchy_value();
    }

    void unlock() {
        if (_this_thread_hierarchical_value != _cur_hierarchical_value) {
            throw std::logic_error("mutex hierarchy violated");
        }

        _this_thread_hierarchical_value = _pre_hierarchical_value;
        _internal_mutex.unlock();
    }

    bool try_lock() {
        check_for_hierarchy_violation();
        if (!_internal_mutex.try_lock()) {
            return false;
        }
        update_hierarchy_value();
        return true;
    }

private:
    void check_for_hierarchy_violation() const {
        if (_this_thread_hierarchical_value <= _cur_hierarchical_value) {
            throw std::logic_error("mutex  hierarchy violated");
        }
    }

    void update_hierarchy_value() {
        _pre_hierarchical_value = _this_thread_hierarchical_value;
        _this_thread_hierarchical_value = _cur_hierarchical_value;
    }

private:
    std::mutex _internal_mutex;

    unsigned long _cur_hierarchical_value;

    unsigned long _pre_hierarchical_value;

    static thread_local unsigned long _this_thread_hierarchical_value;
};

thread_local unsigned long hierarchical_mutex::_this_thread_hierarchical_value(ULONG_MAX);

static void test_hierarchy_lock() {
    hierarchical_mutex  hmtx1(1000);
    hierarchical_mutex  hmtx2(500);
    std::thread t1([&hmtx1, &hmtx2]() {
        hmtx1.lock();
        hmtx2.lock();
        hmtx2.unlock();
        hmtx1.unlock();
        });

    std::thread t2([&hmtx1, &hmtx2]() {
        hmtx2.lock();
        hmtx1.lock();
        hmtx1.unlock();
        hmtx2.unlock();
        });

    t1.join();
    t2.join();
}

int main()
{
    //test_dead_lock();

    //test_safe_lock();

    //test_danger_swap();

    //test_safe_swap();

    //test_safe_swap_scope();

    //test_hierarchy_lock();
}

