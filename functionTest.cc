#include <functional>
#include <iostream>
#include <string>

// 假装是 TCP 客户端，只存"连没连"和"发了几帧"
struct TcpClient {
    bool connected = true;
    int  sent = 0;
    bool write(const std::string& m) {
        if (!connected) return false;
        std::cout << "  [tcp] 发出: " << m << "\n";
        ++sent;
        return true;
    }
    bool isConnected() const { return connected; }
};

// ★ 框架：造两个工具，递给 produce
bool runMediaPipeline(
    const std::function<bool(const std::function<bool(std::string)>&,
                             const std::function<bool()>&)>& produce,
    TcpClient& tcp)
{
    // 工具1：发送器（内部就是 tcp.write）
    auto send  = [&tcp](const std::string& m) { return tcp.write(m); };
    // 工具2：继续检查器（内部就是 tcp.isConnected）
    auto alive = [&tcp]() { return tcp.isConnected(); };

    // 反过来调用户
    return produce(send, alive);
}

int main() {
    TcpClient tcp;

    // ★ 用户：写 produce，只拿工具，不碰 tcp
    auto produce = [](const std::function<bool(std::string)>& send,
                      const std::function<bool()>& alive) -> bool
    {
        for (int i = 0; i < 3; ++i) {
            if (!alive()) return false;
            std::string frame = "frame" + std::to_string(i);
            std::cout << "[user] 采到 " << frame << "\n";
            if (!send(frame)) return false;
        }
        return true;
    };

    bool ok = runMediaPipeline(produce, tcp);
    std::cout << "结果 ok=" << ok << ", 共发 " << tcp.sent << " 帧\n";
}