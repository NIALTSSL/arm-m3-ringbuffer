# ARM Cortex-M3 RingBuffer 实现

这是一个专为ARM Cortex-M3微控制器设计的C++环形缓冲区实现，提供了高效、安全的数据缓冲解决方案。

## 特性

- 🚀 **高性能**: 使用位运算优化，支持2的幂次方大小
- 🔒 **中断安全**: 提供中断安全和非中断安全两种操作模式
- 📦 **模板化设计**: 支持任意数据类型
- 🎯 **ARM优化**: 针对ARM Cortex-M3架构优化
- 📊 **批量操作**: 支持批量推入和弹出操作
- 🛡️ **内存安全**: 使用RAII和移动语义

## 文件结构

- `ringbuffer.hpp` - 基础环形缓冲区实现
- `ringbuffer_arm.hpp` - ARM Cortex-M3特定的中断安全版本
- `example.cpp` - 使用示例和测试代码

## 快速开始

### 基础用法

```cpp
#include "ringbuffer.hpp"

// 创建一个大小为16的int类型ringbuffer
arm::RingBuffer<int, 16> buffer;

// 推入数据
buffer.push(42);

// 弹出数据
int value;
if (buffer.pop(value)) {
    // 使用value
}
```

### 中断安全版本

```cpp
#include "ringbuffer_arm.hpp"

// 创建中断安全的ringbuffer
arm::RingBufferARM<uint8_t, 32> interruptBuffer;

// 在中断服务程序中安全推入数据
interruptBuffer.push(data);

// 在主程序中安全弹出数据
uint8_t received;
if (interruptBuffer.pop(received)) {
    // 处理接收到的数据
}
```

## 编译要求

- C++11或更高版本
- ARM Cortex-M3兼容的编译器（如ARM GCC、ARMCC等）
- 支持内联汇编的编译器

## 编译示例

```bash
# 使用ARM GCC编译
arm-none-eabi-g++ -std=c++11 -O2 -c example.cpp -o example.o

# 链接
arm-none-eabi-g++ example.o -o example.elf
```

## 性能特点

- **时间复杂度**: 所有操作都是O(1)
- **内存使用**: 固定大小，无动态内存分配
- **中断延迟**: 中断安全版本最小化中断禁用时间
- **缓存友好**: 连续内存布局，提高缓存命中率

## 使用场景

- 串口通信缓冲区
- 传感器数据缓冲
- 中断服务程序数据传递
- 实时系统数据队列
- 嵌入式系统通信协议

## 注意事项

1. 缓冲区大小必须是2的幂次方（2, 4, 8, 16, 32, 64, 128, 256等）
2. 中断安全版本会暂时禁用中断，请谨慎使用
3. 在内存受限的环境中，合理选择缓冲区大小
4. 建议在非中断上下文中使用快速版本（push_fast/pop_fast）

## 许可证

本项目采用MIT许可证，详见LICENSE文件。

## 贡献

欢迎提交Issue和Pull Request来改进这个项目！

## 联系方式

如有问题或建议，请在GitHub上创建Issue。
