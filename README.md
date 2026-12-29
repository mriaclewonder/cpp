# AsyncLog

学习B站up主恋恋风尘zack，链接[异步日志系统](https://www.bilibili.com/video/BV14HR8YkEkw/?spm_id_from=333.1387.collection.video_card.click&vd_source=a71cbeb980bf33cb4481cf8fca37f2eb)

一个轻量级的 C++ **异步日志库**。调用方将日志消息提交到线程安全队列后立即返回，由后台工作线程负责将消息顺序写入日志文件，从而避免同步磁盘 I/O 阻塞业务线程。

# Concurrency

学习B站up主主恋恋风尘zack，链接[c++并发编程](https://space.bilibili.com/271469206/lists/1623290?type=season)

学习过程中的各种例子，如线程池，atm消费队列。