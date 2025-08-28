#ifndef RINGBUFFER_HPP
#define RINGBUFFER_HPP

#include <cstdint>
#include <cstddef>
#include <atomic>

namespace arm {

/**
 * @brief 适用于ARM Cortex-M3的环形缓冲区实现
 * @tparam T 数据类型
 * @tparam Size 缓冲区大小（必须是2的幂）
 */
template<typename T, size_t Size>
class RingBuffer {
    static_assert((Size & (Size - 1)) == 0, "Size必须是2的幂");
    static_assert(Size > 0, "Size必须大于0");

private:
    T buffer_[Size];
    volatile uint32_t head_;  // 写入位置
    volatile uint32_t tail_;  // 读取位置
    volatile uint32_t count_; // 当前元素数量

    // 掩码用于快速计算索引
    static constexpr uint32_t MASK = Size - 1;

public:
    /**
     * @brief 构造函数
     */
    RingBuffer() : head_(0), tail_(0), count_(0) {
        // 清零缓冲区
        for (size_t i = 0; i < Size; ++i) {
            buffer_[i] = T{};
        }
    }

    /**
     * @brief 析构函数
     */
    ~RingBuffer() = default;

    /**
     * @brief 禁用拷贝构造
     */
    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    /**
     * @brief 移动构造
     */
    RingBuffer(RingBuffer&& other) noexcept 
        : head_(other.head_), tail_(other.tail_), count_(other.count_) {
        for (size_t i = 0; i < Size; ++i) {
            buffer_[i] = std::move(other.buffer_[i]);
        }
        other.head_ = 0;
        other.tail_ = 0;
        other.count_ = 0;
    }

    /**
     * @brief 移动赋值
     */
    RingBuffer& operator=(RingBuffer&& other) noexcept {
        if (this != &other) {
            head_ = other.head_;
            tail_ = other.tail_;
            count_ = other.count_;
            for (size_t i = 0; i < Size; ++i) {
                buffer_[i] = std::move(other.buffer_[i]);
            }
            other.head_ = 0;
            other.tail_ = 0;
            other.count_ = 0;
        }
        return *this;
    }

    /**
     * @brief 检查缓冲区是否为空
     * @return true如果为空
     */
    bool empty() const volatile {
        return count_ == 0;
    }

    /**
     * @brief 检查缓冲区是否已满
     * @return true如果已满
     */
    bool full() const volatile {
        return count_ == Size;
    }

    /**
     * @brief 获取当前元素数量
     * @return 元素数量
     */
    uint32_t size() const volatile {
        return count_;
    }

    /**
     * @brief 获取缓冲区容量
     * @return 缓冲区容量
     */
    constexpr size_t capacity() const {
        return Size;
    }

    /**
     * @brief 获取可用空间
     * @return 可用空间数量
     */
    uint32_t available() const volatile {
        return Size - count_;
    }

    /**
     * @brief 清空缓冲区
     */
    void clear() volatile {
        head_ = 0;
        tail_ = 0;
        count_ = 0;
    }

    /**
     * @brief 推入元素到缓冲区（非阻塞）
     * @param item 要推入的元素
     * @return true如果成功推入
     */
    bool push(const T& item) volatile {
        if (full()) {
            return false;
        }
        
        buffer_[head_] = item;
        head_ = (head_ + 1) & MASK;
        count_++;
        return true;
    }

    /**
     * @brief 推入元素到缓冲区（非阻塞，移动语义）
     * @param item 要推入的元素
     * @return true如果成功推入
     */
    bool push(T&& item) volatile {
        if (full()) {
            return false;
        }
        
        buffer_[head_] = std::move(item);
        head_ = (head_ + 1) & MASK;
        count_++;
        return true;
    }

    /**
     * @brief 从缓冲区弹出元素（非阻塞）
     * @param item 输出参数，存储弹出的元素
     * @return true如果成功弹出
     */
    bool pop(T& item) volatile {
        if (empty()) {
            return false;
        }
        
        item = std::move(buffer_[tail_]);
        tail_ = (tail_ + 1) & MASK;
        count_--;
        return true;
    }

    /**
     * @brief 查看缓冲区头部元素但不移除
     * @param item 输出参数，存储头部元素
     * @return true如果成功获取
     */
    bool peek(T& item) const volatile {
        if (empty()) {
            return false;
        }
        
        item = buffer_[tail_];
        return true;
    }

    /**
     * @brief 获取指定位置的元素（不检查边界）
     * @param index 元素索引
     * @return 元素引用
     */
    T& operator[](size_t index) {
        return buffer_[(tail_ + index) & MASK];
    }

    /**
     * @brief 获取指定位置的元素（不检查边界，const版本）
     * @param index 元素索引
     * @return 元素const引用
     */
    const T& operator[](size_t index) const {
        return buffer_[(tail_ + index) & MASK];
    }

    /**
     * @brief 安全获取指定位置的元素
     * @param index 元素索引
     * @param item 输出参数
     * @return true如果索引有效
     */
    bool at(size_t index, T& item) const volatile {
        if (index >= count_) {
            return false;
        }
        
        item = buffer_[(tail_ + index) & MASK];
        return true;
    }

    /**
     * @brief 批量推入元素
     * @param items 元素数组
     * @param count 元素数量
     * @return 实际推入的元素数量
     */
    uint32_t push_batch(const T* items, uint32_t count) volatile {
        uint32_t pushed = 0;
        for (uint32_t i = 0; i < count && !full(); ++i) {
            if (push(items[i])) {
                pushed++;
            } else {
                break;
            }
        }
        return pushed;
    }

    /**
     * @brief 批量弹出元素
     * @param items 输出数组
     * @param count 最大弹出数量
     * @return 实际弹出的元素数量
     */
    uint32_t pop_batch(T* items, uint32_t count) volatile {
        uint32_t popped = 0;
        for (uint32_t i = 0; i < count && !empty(); ++i) {
            if (pop(items[i])) {
                popped++;
            } else {
                break;
            }
        }
        return popped;
    }
};

} // namespace arm

#endif // RINGBUFFER_HPP
