#include "ringbuffer.hpp"
#include <iostream>
#include <cstring>

// 简单的数据包结构
struct Packet {
    uint8_t data[64];
    uint16_t length;
    uint32_t timestamp;
    
    Packet() : length(0), timestamp(0) {
        std::memset(data, 0, sizeof(data));
    }
    
    Packet(const uint8_t* src, uint16_t len, uint32_t ts) : length(len), timestamp(ts) {
        std::memcpy(data, src, std::min(len, static_cast<uint16_t>(64)));
    }
};

int main() {
    // 创建一个大小为16的Packet类型ringbuffer
    arm::RingBuffer<Packet, 16> packetBuffer;
    
    std::cout << "RingBuffer容量: " << packetBuffer.capacity() << std::endl;
    std::cout << "当前大小: " << packetBuffer.size() << std::endl;
    std::cout << "是否为空: " << (packetBuffer.empty() ? "是" : "否") << std::endl;
    
    // 创建一些测试数据包
    uint8_t testData1[] = "Hello World!";
    uint8_t testData2[] = "ARM Cortex-M3";
    uint8_t testData3[] = "RingBuffer Test";
    
    Packet p1(testData1, sizeof(testData1), 1000);
    Packet p2(testData2, sizeof(testData2), 2000);
    Packet p3(testData3, sizeof(testData3), 3000);
    
    // 推入数据包
    std::cout << "\n推入数据包..." << std::endl;
    if (packetBuffer.push(p1)) {
        std::cout << "推入数据包1成功" << std::endl;
    }
    
    if (packetBuffer.push(std::move(p2))) {
        std::cout << "推入数据包2成功" << std::endl;
    }
    
    if (packetBuffer.push(p3)) {
        std::cout << "推入数据包3成功" << std::endl;
    }
    
    std::cout << "当前大小: " << packetBuffer.size() << std::endl;
    std::cout << "可用空间: " << packetBuffer.available() << std::endl;
    
    // 查看但不移除第一个数据包
    Packet peekPacket;
    if (packetBuffer.peek(peekPacket)) {
        std::cout << "\n查看第一个数据包:" << std::endl;
        std::cout << "数据: " << peekPacket.data << std::endl;
        std::cout << "长度: " << peekPacket.length << std::endl;
        std::cout << "时间戳: " << peekPacket.timestamp << std::endl;
    }
    
    // 弹出数据包
    std::cout << "\n弹出数据包..." << std::endl;
    Packet receivedPacket;
    
    while (packetBuffer.pop(receivedPacket)) {
        std::cout << "弹出数据包:" << std::endl;
        std::cout << "数据: " << receivedPacket.data << std::endl;
        std::cout << "长度: " << receivedPacket.length << std::endl;
        std::cout << "时间戳: " << receivedPacket.timestamp << std::endl;
        std::cout << "---" << std::endl;
    }
    
    std::cout << "当前大小: " << packetBuffer.size() << std::endl;
    std::cout << "是否为空: " << (packetBuffer.empty() ? "是" : "否") << std::endl;
    
    // 测试批量操作
    std::cout << "\n测试批量操作..." << std::endl;
    
    Packet packets[5];
    for (int i = 0; i < 5; ++i) {
        char data[64];
        snprintf(data, sizeof(data), "批量数据包%d", i);
        packets[i] = Packet(reinterpret_cast<uint8_t*>(data), strlen(data), 4000 + i);
    }
    
    uint32_t pushed = packetBuffer.push_batch(packets, 5);
    std::cout << "批量推入了 " << pushed << " 个数据包" << std::endl;
    
    Packet receivedPackets[10];
    uint32_t popped = packetBuffer.pop_batch(receivedPackets, 10);
    std::cout << "批量弹出了 " << popped << " 个数据包" << std::endl;
    
    // 测试边界情况
    std::cout << "\n测试边界情况..." << std::endl;
    
    // 尝试推入超过容量的数据包
    for (int i = 0; i < 20; ++i) {
        char data[64];
        snprintf(data, sizeof(data), "边界测试%d", i);
        Packet p(reinterpret_cast<uint8_t*>(data), strlen(data), 5000 + i);
        
        if (!packetBuffer.push(p)) {
            std::cout << "缓冲区已满，无法推入更多数据包" << std::endl;
            break;
        }
    }
    
    std::cout << "缓冲区已满状态: " << (packetBuffer.full() ? "是" : "否") << std::endl;
    std::cout << "当前大小: " << packetBuffer.size() << std::endl;
    
    // 清空缓冲区
    packetBuffer.clear();
    std::cout << "清空后大小: " << packetBuffer.size() << std::endl;
    std::cout << "是否为空: " << (packetBuffer.empty() ? "是" : "否") << std::endl;
    
    return 0;
}
