#pragma once
#include <vector>

// Deque vòng tự cài: dùng cho BFS và 0-1 BFS. Mọi thao tác O(1) khấu hao.
class Deque {
    std::vector<int> a = std::vector<int>(16);
    int head = 0, sz = 0;
    // O(n): nhân đôi mảng khi đầy
    void grow() {
        std::vector<int> b(a.size() * 2);
        for (int i = 0; i < sz; i++) b[i] = a[(head + i) % a.size()];
        a.swap(b);
        head = 0;
    }
public:
    bool empty() const { return sz == 0; }
    void pushBack(int x) {
        if (sz == (int)a.size()) grow();
        a[(head + sz++) % a.size()] = x;
    }
    void pushFront(int x) {
        if (sz == (int)a.size()) grow();
        head = (head + a.size() - 1) % a.size();
        a[head] = x;
        sz++;
    }
    // Chỉ gọi khi !empty()
    int popFront() {
        int x = a[head];
        head = (head + 1) % a.size();
        sz--;
        return x;
    }
};
