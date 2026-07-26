#include "../src/utils/dsa/static_queue.hpp"
#include <cassert>

int main() {
    constexpr char QUEUE_SIZE = 10;
    static constexpr char values[] = {1, 2, 3, 4, 5, 6};

    utils::dsa::StaticQueue<char, QUEUE_SIZE> queue;

    assert(queue.empty());
    assert(!queue.full());
    assert(queue.size() == 0);
    assert(queue.capacity() == QUEUE_SIZE);

    queue.enqueue(values[0]);
    assert(queue.size() == 1);

    queue.enqueue(values[1]);
    queue.enqueue(values[2]);

    assert(queue.dequeue() == values[0]);

    return 0;
}