#include <pthread.h>
#include <atomic>
#include <cassert>

// A failed compare_exchange with the single order acq_rel uses the failure order acquire
// ([atomics.types.operations]). When it fails, it read the release store of `flag`,
// so the store to `data` must be visible.

std::atomic<int> data(0);
std::atomic<int> flag(0);

void t0()
{
	data.store(1, std::memory_order_relaxed);
	flag.store(1, std::memory_order_release);
}

void t1()
{
	int expected = 0;
	if (!flag.compare_exchange_strong(expected, 2, std::memory_order_acq_rel)) {
		assert(expected == 1);
		assert(data.load(std::memory_order_relaxed) == 1);
	}
}

int main()
{
	pthread_t threads[2];

	pthread_create(
		&threads[0],
		nullptr,
		[](void*) -> void* {t0(); return nullptr;},
		nullptr);
	pthread_create(
		&threads[1],
		nullptr,
		[](void*) -> void* {t1(); return nullptr;},
		nullptr);
	for (auto i = 0; i < 2; ++i) {
		pthread_join(threads[i], nullptr);
	}

	return 0;
}
