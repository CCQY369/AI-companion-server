#include <thread>
#include <mutex>
#include <vector>
#include <queue>
#include <future>
#include <condition_variable>
#include <functional>
#include "ThreadPool.h"

ThreadPool::ThreadPool(size_t size)
{
	for (int i = 0; i < size; i++)
	{
		workers.emplace_back([this]
			{
				while (1)
				{
					std::function<void()>task;

					{
						std::unique_lock<std::mutex>lock(queue_mutex);
						cv.wait(lock, [this]
							{
								return this->finish || !this->task_queue.empty();
							});

						if (this->finish && this->task_queue.empty()) {
							return;
						}

						task = std::move(task_queue.front());
						task_queue.pop();
					}

					task();
				}
			});
	}
}

ThreadPool::~ThreadPool()
{
	{
		std::unique_lock<std::mutex>lock(queue_mutex);
		finish = true;
	}

	cv.notify_all();

	for (auto& woker : workers) {
		if (woker.joinable()) {
			woker.join();
		}
	}
}
