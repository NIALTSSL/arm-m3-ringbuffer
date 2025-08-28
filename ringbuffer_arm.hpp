#ifndef RINGBUFFER_ARM_HPP
#define RINGBUFFER_ARM_HPP

#include <cstdint>
#include <cstddef>

namespace arm {

/**
 * @brief ARM Cortex-M3特定的中断安全环形缓冲区
 * @tparam T 数据类型
 * @tparam Size 缓冲区大小（必须是2的幂）
 */
template<typename T, size_t Size>
class RingBufferARM {
    static_assert((Size & (Size - 1)) == 0, "Size必须是2的幂");
    static_assert(Size > 0, "Size必须大于0");

private:
    T buffer_[Size];
    volatile uint32_t head_;  // 写入位置
    volatile uint32_t tail_;  // 读取位置
    volatile uint32_t count_; // 当前元素数量

    // 掩码用于快速计算索引
    static constexpr uint32_t MASK = Size - 1;

    // ARM Cortex-M3特定的中断控制
    struct InterruptControl {
        static inline uint32_t disable_interrupts() {
            uint32_t primask;
            __asm volatile("mrs %0, primask" : "=r" (primask));
            __asm volatile("cpsid i" : : : "memory");
            return primask;
        }
        
        static inline void restore_interrupts(uint32_t primask) {
            if (!(primask & 0x1)) {
                __asm volatile("cpsie i" : : : "memory");
            }
        }
        
        static inline void enable_interrupts() {
            __asm volatile("cpsie i" : : : "memory");
        }
    };

public:
    /**
     * @brief 构造函数
     */
    RingBufferARM() : head_(0), tail_(0), count_(0) {
        // 清零缓冲区
        for (size_t i = 0; i < Size; ++i) {
            buffer_[i] = T{};
        }
    }

    /**
     * @brief 析构函数
     */
    ~RingBufferARM() = default;

    /**
     * @brief 禁用拷贝构造
     */
    RingBufferARM(const RingBufferARM&) = delete;
    RingBufferARM& operator=(const RingBufferARM&) = delete;

    /**
     * @brief 移动构造
     */
    RingBufferARM(RingBufferARM&& other) noexcept 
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
    RingBufferARM& operator=(RingBufferARM&& other) noexcept {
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
     * @brief 检查缓冲区是否为空（中断安全）
     * @return true如果为空
     */
    bool empty() const volatile {
        return count_ == 0;
    }

    /**
     * @brief 检查缓冲区是否已满（中断安全）
     * @return true如果已满
     */
    bool full() const volatile {
        return count_ == Size;
    }

    /**
     * @brief 获取当前元素数量（中断安全）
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
     * @brief 获取可用空间（中断安全）
     * @return 可用空间数量
     */
    uint32_t available() const volatile {
        return Size - count_;
    }

    /**
     * @brief 清空缓冲区（中断安全）
     */
    void clear() volatile {
        uint32_t primask = InterruptControl::disable_interrupts();
        head_ = 0;
        tail_ = 0;
        count_ = 0;
        InterruptControl::restore_interrupts(primask);
    }

    /**
     * @brief 推入元素到缓冲区（中断安全）
     * @param item 要推入的元素
     * @return true如果成功推入
     */
    bool push(const T& item) volatile {
        uint32_t primask = InterruptControl::disable_interrupts();
        
        if (count_ >= Size) {
            InterruptControl::restore_interrupts(primask);
            return false;
        }
        
        buffer_[head_] = item;
        head_ = (head_ + 1) & MASK;
        count_++;
        
        InterruptControl::restore_interrupts(primask);
        return true;
    }

    /**
     * @brief 推入元素到缓冲区（中断安全，移动语义）
     * @param item 要推入的元素
     * @return true如果成功推入
     */
    bool push(T&& item) volatile {
        uint32_t primask = InterruptControl::disable_interrupts();
        
        if (count_ >= Size) {
            InterruptControl::restore_interrupts(primask);
            return false;
        }
        
        buffer_[head_] = std::move(item);
        head_ = (head_ + 1) & MASK;
        count_++;
        
        InterruptControl::restore_interrupts(primask);
        return true;
    }

    /**
     * @brief 从缓冲区弹出元素（中断安全）
     * @param item 输出参数，存储弹出的元素
     * @return true如果成功弹出
     */
    bool pop(T& item) volatile {
        uint32_t primask = InterruptControl::disable_interrupts();
        
        if (count_ == 0) {
            InterruptControl::restore_interrupts(primask);
            return false;
        }
        
        item = std::move(buffer_[tail_]);
        tail_ = (tail_ + 1) & MASK;
        count_--;
        
        InterruptControl::restore_interrupts(primask);
        return true;
    }

    /**
     * @brief 查看缓冲区头部元素但不移除（中断安全）
     * @param item 输出参数，存储头部元素
     * @return true如果成功获取
     */
    bool peek(T& item) const volatile {
        if (count_ == 0) {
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
     * @brief 安全获取指定位置的元素（中断安全）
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
     * @brief 批量推入元素（中断安全）
     * @param items 元素数组
     * @param count 元素数量
     * @return 实际推入的元素数量
     */
    uint32_t push_batch(const T* items, uint32_t count) volatile {
        uint32_t primask = InterruptControl::disable_interrupts();
        uint32_t pushed = 0;
        
        for (uint32_t i = 0; i < count && count_ < Size; ++i) {
            buffer_[head_] = items[i];
            head_ = (head_ + 1) & MASK;
            count_++;
            pushed++;
        }
        
        InterruptControl::restore_interrupts(primask);
        return pushed;
    }

    /**
     * @brief 批量弹出元素（中断安全）
     * @param items 输出数组
     * @param count 最大弹出数量
     * @return 实际弹出的元素数量
     */
    uint32_t pop_batch(T* items, uint32_t count) volatile {
        uint32_t primask = InterruptControl::disable_interrupts();
        uint32_t popped = 0;
        
        for (uint32_t i = 0; i < count && count_ > 0; ++i) {
            items[i] = std::move(buffer_[tail_]);
            tail_ = (tail_ + 1) & MASK;
            count_--;
            popped++;
        }
        
        InterruptControl::restore_interrupts(primask);
        return popped;
    }

    /**
     * @brief 非中断安全的快速推入（用于非中断上下文）
     * @param item 要推入的元素
     * @return true如果成功推入
     */
    bool push_fast(const T& item) volatile {
        if (count_ >= Size) {
            return false;
        }
        
        buffer_[head_] = item;
        head_ = (head_ + 1) & MASK;
        count_++;
        return true;
    }

    /**
     * @brief 非中断安全的快速弹出（用于非中断上下文）
     * @param item 输出参数，存储弹出的元素
     * @return true如果成功弹出
     */
    bool pop_fast(T& item) volatile {
        if (count_ == 0) {
            return false;
        }
        
        item = std::move(buffer_[tail_]);
        tail_ = (tail_ + 1) & MASK;
        count_--;
        return true;
    }

    /**
     * @brief 获取缓冲区使用率（中断安全）
     * @return 使用率百分比（0-100）
     */
    uint32_t usage_percentage() const volatile {
        return (count_ * 100) / Size;
    }

    /**
     * @brief 检查缓冲区是否接近满（中断安全）
     * @param threshold 阈值百分比（默认80%）
     * @return true如果接近满
     */
    bool near_full(uint32_t threshold = 80) const volatile {
        return usage_percentage() >= threshold;
    }

    /**
     * @brief 检查缓冲区是否接近空（中断安全）
     * @param threshold 阈值百分比（默认20%）
     * @return true如果接近空
     */
    bool near_empty(uint32_t threshold = 20) const volatile {
        return usage_percentage() <= threshold;
    }
};

} // namespace arm

#endif // RINGBUFFER_ARM_HPP
