#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include "exceptions.hpp"

#include <cstddef>

namespace sjtu { 

template<class T>
class deque {
private:
    static const size_t BLOCK_SIZE = 256;
    T** map;
    size_t map_size;
    size_t start_idx;
    size_t sz;

    void reallocate_map() {
        size_t new_map_size = map_size == 0 ? 8 : map_size * 3;
        T** new_map = new T*[new_map_size];
        for (size_t i = 0; i < new_map_size; ++i) new_map[i] = nullptr;
        
        if (sz == 0) {
            if (map) {
                for (size_t i = 0; i < map_size; ++i) {
                    if (map[i]) delete[] reinterpret_cast<char*>(map[i]);
                }
                delete[] map;
            }
            map = new_map;
            map_size = new_map_size;
            start_idx = (new_map_size * BLOCK_SIZE) / 2;
            return;
        }

        size_t start_block = start_idx / BLOCK_SIZE;
        size_t end_block = (start_idx + sz - 1) / BLOCK_SIZE;
        size_t num_active_blocks = end_block - start_block + 1;
        size_t new_start_block = (new_map_size - num_active_blocks) / 2;
        
        for (size_t i = 0; i < num_active_blocks; ++i) {
            new_map[new_start_block + i] = map[start_block + i];
        }
        
        for (size_t i = 0; i < map_size; ++i) {
            if (map[i] && (i < start_block || i > end_block)) {
                delete[] reinterpret_cast<char*>(map[i]);
            }
        }
        
        size_t new_start_idx = new_start_block * BLOCK_SIZE + (start_idx % BLOCK_SIZE);
        delete[] map;
        map = new_map;
        map_size = new_map_size;
        start_idx = new_start_idx;
    }

public:
    class const_iterator;
    class iterator {
        friend class deque;
        friend class const_iterator;
    private:
        deque* dq;
        size_t virtual_idx;
    public:
        iterator(deque* dq = nullptr, size_t virtual_idx = 0) : dq(dq), virtual_idx(virtual_idx) {}
        
        iterator operator+(const int &n) const {
            return iterator(dq, virtual_idx + n);
        }
        iterator operator-(const int &n) const {
            return iterator(dq, virtual_idx - n);
        }
        int operator-(const iterator &rhs) const {
            if (dq != rhs.dq) throw invalid_iterator();
            return virtual_idx - rhs.virtual_idx;
        }
        iterator& operator+=(const int &n) {
            virtual_idx += n;
            return *this;
        }
        iterator& operator-=(const int &n) {
            virtual_idx -= n;
            return *this;
        }
        iterator operator++(int) {
            iterator tmp = *this;
            virtual_idx++;
            return tmp;
        }
        iterator& operator++() {
            virtual_idx++;
            return *this;
        }
        iterator operator--(int) {
            iterator tmp = *this;
            virtual_idx--;
            return tmp;
        }
        iterator& operator--() {
            virtual_idx--;
            return *this;
        }
        T& operator*() const {
            if (!dq || virtual_idx < dq->start_idx || virtual_idx >= dq->start_idx + dq->sz) throw invalid_iterator();
            return dq->map[virtual_idx / BLOCK_SIZE][virtual_idx % BLOCK_SIZE];
        }
        T* operator->() const noexcept {
            return &(dq->map[virtual_idx / BLOCK_SIZE][virtual_idx % BLOCK_SIZE]);
        }
        bool operator==(const iterator &rhs) const {
            return dq == rhs.dq && virtual_idx == rhs.virtual_idx;
        }
        bool operator==(const const_iterator &rhs) const {
            return dq == rhs.dq && virtual_idx == rhs.virtual_idx;
        }
        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }
    };
    
    class const_iterator {
        friend class deque;
        friend class iterator;
    private:
        const deque* dq;
        size_t virtual_idx;
    public:
        const_iterator(const deque* dq = nullptr, size_t virtual_idx = 0) : dq(dq), virtual_idx(virtual_idx) {}
        const_iterator(const iterator &other) : dq(other.dq), virtual_idx(other.virtual_idx) {}
        
        const_iterator operator+(const int &n) const {
            return const_iterator(dq, virtual_idx + n);
        }
        const_iterator operator-(const int &n) const {
            return const_iterator(dq, virtual_idx - n);
        }
        int operator-(const const_iterator &rhs) const {
            if (dq != rhs.dq) throw invalid_iterator();
            return virtual_idx - rhs.virtual_idx;
        }
        const_iterator& operator+=(const int &n) {
            virtual_idx += n;
            return *this;
        }
        const_iterator& operator-=(const int &n) {
            virtual_idx -= n;
            return *this;
        }
        const_iterator operator++(int) {
            const_iterator tmp = *this;
            virtual_idx++;
            return tmp;
        }
        const_iterator& operator++() {
            virtual_idx++;
            return *this;
        }
        const_iterator operator--(int) {
            const_iterator tmp = *this;
            virtual_idx--;
            return tmp;
        }
        const_iterator& operator--() {
            virtual_idx--;
            return *this;
        }
        const T& operator*() const {
            if (!dq || virtual_idx < dq->start_idx || virtual_idx >= dq->start_idx + dq->sz) throw invalid_iterator();
            return dq->map[virtual_idx / BLOCK_SIZE][virtual_idx % BLOCK_SIZE];
        }
        const T* operator->() const noexcept {
            return &(dq->map[virtual_idx / BLOCK_SIZE][virtual_idx % BLOCK_SIZE]);
        }
        bool operator==(const iterator &rhs) const {
            return dq == rhs.dq && virtual_idx == rhs.virtual_idx;
        }
        bool operator==(const const_iterator &rhs) const {
            return dq == rhs.dq && virtual_idx == rhs.virtual_idx;
        }
        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }
    };

    deque() : map(nullptr), map_size(0), start_idx(0), sz(0) {
        reallocate_map();
    }
    
    deque(const deque &other) : map(nullptr), map_size(0), start_idx(0), sz(0) {
        map_size = other.map_size;
        start_idx = other.start_idx;
        sz = other.sz;
        if (map_size > 0) {
            map = new T*[map_size];
            for (size_t i = 0; i < map_size; ++i) map[i] = nullptr;
            if (sz > 0) {
                size_t start_block = start_idx / BLOCK_SIZE;
                size_t end_block = (start_idx + sz - 1) / BLOCK_SIZE;
                for (size_t i = start_block; i <= end_block; ++i) {
                    map[i] = reinterpret_cast<T*>(new char[BLOCK_SIZE * sizeof(T)]);
                }
                size_t constructed = 0;
                try {
                    for (size_t i = 0; i < sz; ++i) {
                        size_t v_idx = start_idx + i;
                        new (map[v_idx / BLOCK_SIZE] + (v_idx % BLOCK_SIZE)) T(other.map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE]);
                        constructed++;
                    }
                } catch (...) {
                    for (size_t i = 0; i < constructed; ++i) {
                        size_t v_idx = start_idx + i;
                        map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE].~T();
                    }
                    for (size_t i = start_block; i <= end_block; ++i) {
                        delete[] reinterpret_cast<char*>(map[i]);
                    }
                    delete[] map;
                    throw;
                }
            }
        }
    }
    
    ~deque() {
        clear();
        if (map) {
            delete[] map;
        }
    }
    
    deque &operator=(const deque &other) {
        if (this == &other) return *this;
        clear();
        if (map) {
            delete[] map;
            map = nullptr;
        }
        map_size = other.map_size;
        start_idx = other.start_idx;
        sz = other.sz;
        if (map_size > 0) {
            map = new T*[map_size];
            for (size_t i = 0; i < map_size; ++i) map[i] = nullptr;
            if (sz > 0) {
                size_t start_block = start_idx / BLOCK_SIZE;
                size_t end_block = (start_idx + sz - 1) / BLOCK_SIZE;
                for (size_t i = start_block; i <= end_block; ++i) {
                    map[i] = reinterpret_cast<T*>(new char[BLOCK_SIZE * sizeof(T)]);
                }
                size_t constructed = 0;
                try {
                    for (size_t i = 0; i < sz; ++i) {
                        size_t v_idx = start_idx + i;
                        new (map[v_idx / BLOCK_SIZE] + (v_idx % BLOCK_SIZE)) T(other.map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE]);
                        constructed++;
                    }
                } catch (...) {
                    for (size_t i = 0; i < constructed; ++i) {
                        size_t v_idx = start_idx + i;
                        map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE].~T();
                    }
                    for (size_t i = start_block; i <= end_block; ++i) {
                        delete[] reinterpret_cast<char*>(map[i]);
                    }
                    delete[] map;
                    map = nullptr;
                    map_size = 0;
                    start_idx = 0;
                    sz = 0;
                    throw;
                }
            }
        }
        return *this;
    }
    
    T & at(const size_t &pos) {
        if (pos >= sz) throw index_out_of_bound();
        size_t v_idx = start_idx + pos;
        return map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE];
    }
    const T & at(const size_t &pos) const {
        if (pos >= sz) throw index_out_of_bound();
        size_t v_idx = start_idx + pos;
        return map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE];
    }
    T & operator[](const size_t &pos) {
        if (pos >= sz) throw index_out_of_bound();
        size_t v_idx = start_idx + pos;
        return map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE];
    }
    const T & operator[](const size_t &pos) const {
        if (pos >= sz) throw index_out_of_bound();
        size_t v_idx = start_idx + pos;
        return map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE];
    }
    
    const T & front() const {
        if (sz == 0) throw container_is_empty();
        return map[start_idx / BLOCK_SIZE][start_idx % BLOCK_SIZE];
    }
    const T & back() const {
        if (sz == 0) throw container_is_empty();
        size_t v_idx = start_idx + sz - 1;
        return map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE];
    }
    
    iterator begin() { return iterator(this, start_idx); }
    const_iterator cbegin() const { return const_iterator(this, start_idx); }
    iterator end() { return iterator(this, start_idx + sz); }
    const_iterator cend() const { return const_iterator(this, start_idx + sz); }
    
    bool empty() const { return sz == 0; }
    size_t size() const { return sz; }
    
    void clear() {
        if (sz > 0) {
            for (size_t i = 0; i < sz; ++i) {
                size_t v_idx = start_idx + i;
                map[v_idx / BLOCK_SIZE][v_idx % BLOCK_SIZE].~T();
            }
            sz = 0;
        }
        for (size_t i = 0; i < map_size; ++i) {
            if (map[i]) {
                delete[] reinterpret_cast<char*>(map[i]);
                map[i] = nullptr;
            }
        }
        if (map_size > 0) {
            start_idx = (map_size * BLOCK_SIZE) / 2;
        }
    }
    
    iterator insert(iterator pos, const T &value) {
        if (pos.dq != this || pos.virtual_idx < start_idx || pos.virtual_idx > start_idx + sz) {
            throw invalid_iterator();
        }
        size_t offset = pos.virtual_idx - start_idx;
        if (offset == 0) {
            push_front(value);
            return begin();
        }
        if (offset == sz) {
            push_back(value);
            return begin() + offset;
        }
        if (offset < sz / 2) {
            push_front(front());
            for (size_t i = 1; i < offset; ++i) {
                (*this)[i] = (*this)[i + 1];
            }
            (*this)[offset] = value;
            return begin() + offset;
        } else {
            push_back(back());
            for (size_t i = sz - 2; i > offset; --i) {
                (*this)[i] = (*this)[i - 1];
            }
            (*this)[offset] = value;
            return begin() + offset;
        }
    }
    
    iterator erase(iterator pos) {
        if (pos.dq != this || pos.virtual_idx < start_idx || pos.virtual_idx >= start_idx + sz) {
            throw invalid_iterator();
        }
        size_t offset = pos.virtual_idx - start_idx;
        if (offset == 0) {
            pop_front();
            return begin();
        }
        if (offset == sz - 1) {
            pop_back();
            return end();
        }
        if (offset < sz / 2) {
            for (size_t i = offset; i > 0; --i) {
                (*this)[i] = (*this)[i - 1];
            }
            pop_front();
            return begin() + offset;
        } else {
            for (size_t i = offset; i < sz - 1; ++i) {
                (*this)[i] = (*this)[i + 1];
            }
            pop_back();
            return begin() + offset;
        }
    }
    
    void push_back(const T &value) {
        if (start_idx + sz == map_size * BLOCK_SIZE) {
            reallocate_map();
        }
        size_t v_idx = start_idx + sz;
        size_t b_idx = v_idx / BLOCK_SIZE;
        size_t p_idx = v_idx % BLOCK_SIZE;
        if (!map[b_idx]) {
            map[b_idx] = reinterpret_cast<T*>(new char[BLOCK_SIZE * sizeof(T)]);
        }
        new (map[b_idx] + p_idx) T(value);
        sz++;
    }
    
    void push_front(const T &value) {
        if (start_idx == 0) {
            reallocate_map();
        }
        size_t v_idx = start_idx - 1;
        size_t b_idx = v_idx / BLOCK_SIZE;
        size_t p_idx = v_idx % BLOCK_SIZE;
        if (!map[b_idx]) {
            map[b_idx] = reinterpret_cast<T*>(new char[BLOCK_SIZE * sizeof(T)]);
        }
        new (map[b_idx] + p_idx) T(value);
        start_idx--;
        sz++;
    }
    
    void pop_back() {
        if (sz == 0) throw container_is_empty();
        size_t v_idx = start_idx + sz - 1;
        size_t b_idx = v_idx / BLOCK_SIZE;
        size_t p_idx = v_idx % BLOCK_SIZE;
        map[b_idx][p_idx].~T();
        sz--;
        if (p_idx == 0 || sz == 0) {
            if (map[b_idx]) {
                delete[] reinterpret_cast<char*>(map[b_idx]);
                map[b_idx] = nullptr;
            }
        }
    }
    
    void pop_front() {
        if (sz == 0) throw container_is_empty();
        size_t b_idx = start_idx / BLOCK_SIZE;
        size_t p_idx = start_idx % BLOCK_SIZE;
        map[b_idx][p_idx].~T();
        sz--;
        start_idx++;
        if (p_idx == BLOCK_SIZE - 1 || sz == 0) {
            if (map[b_idx]) {
                delete[] reinterpret_cast<char*>(map[b_idx]);
                map[b_idx] = nullptr;
            }
        }
    }
};

}

#endif