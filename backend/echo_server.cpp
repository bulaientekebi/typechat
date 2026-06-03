/**
 * Echo Server —— 聊天系统的最简原子
 * 
 * 功能：接收客户端发来的任意文字，原样返回
 * 
 * 编译：g++ echo_server.cpp -o echo_server
 * 运行：./echo_server
 * 测试：另开终端，telnet localhost 8080
 */

#include <iostream>
#include <cstring>
#include <sys/socket.h>   // socket / bind / listen / accept
#include <netinet/in.h>   // sockaddr_in 结构体
#include <arpa/inet.h>    // inet_ntop / inet_pton
#include <unistd.h>       // read / write / close

int main() {
    // ============================================================
    // 步骤1: 创建 socket —— 生成一根"水管"
    // ============================================================
    // AF_INET      → IPv4 协议
    // SOCK_STREAM  → TCP（流式传输，可靠）
    // 0            → 自动选择协议（TCP）
    // 返回值        → 文件描述符（Linux 万物皆文件，socket 也是文件）
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "创建 socket 失败!" << std::endl;
        return 1;
    }
    std::cout << "[1] socket 创建成功，文件描述符: " << server_fd << std::endl;

    // ============================================================
    // 步骤2: bind —— 把水管接到 8080 号接口上
    // ============================================================
    // 告诉操作系统：这个 socket 负责监听 8080 端口
    // 客户端连接时，会通过这个端口找到我们的服务端
    sockaddr_in address{};
    address.sin_family      = AF_INET;           // IPv4
    address.sin_addr.s_addr = INADDR_ANY;        // 监听所有网卡（127.0.0.1 + 外网IP）
    address.sin_port        = htons(8080);       // 端口 8080，htons 转换字节序

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "绑定端口失败! 端口可能被占用" << std::endl;
        close(server_fd);
        return 1;
    }
    std::cout << "[2] 绑定端口 8080 成功" << std::endl;

    // ============================================================
    // 步骤3: listen —— 竖起耳朵等连接
    // ============================================================
    // 第二个参数 3：等待队列最大长度
    // 同时来 5 个连接请求，系统只排队 3 个，多余的直接拒绝
    if (listen(server_fd, 3) < 0) {
        std::cerr << "监听失败!" << std::endl;
        close(server_fd);
        return 1;
    }
    std::cout << "[3] 开始监听，等待客户端连接..." << std::endl;
    std::cout << "    测试方法: 另开终端执行 telnet localhost 8080" << std::endl;
    std::cout << "-------------------------------------------" << std::endl;

    // ============================================================
    // 步骤4: accept —— 有人来接水管了
    // ============================================================
    // accept() 是阻塞的：没有客户端连接时，程序卡在这里不动
    // 一旦有客户端连上来，accept() 返回一个新的 socket（client_fd）
    // 之后和这个客户端的通信都通过 client_fd
    sockaddr_in client_addr{};
    socklen_t client_len = sizeof(client_addr);
    
    int client_fd = accept(server_fd, (sockaddr*)&client_addr, &client_len);
    if (client_fd < 0) {
        std::cerr << "接受连接失败!" << std::endl;
        close(server_fd);
        return 1;
    }
    
    // 打印客户端信息
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
    int client_port = ntohs(client_addr.sin_port);
    
    std::cout << "[4] 客户端已连接!" << std::endl;
    std::cout << "    客户端IP: " << client_ip << std::endl;
    std::cout << "    客户端端口: " << client_port << std::endl;
    std::cout << "-------------------------------------------" << std::endl;

    // ============================================================
    // 步骤5: 收发循环 —— 聊天的核心
    // ============================================================
    // read() 是阻塞的：客户端不发数据，服务端卡在这里等
    // 客户端发送什么，服务端就原样返回什么（Echo）
    
    char buffer[1024];  // 接收缓冲区，最多一次读 1024 字节
    
    while (true) {
        // 清空缓冲区
        memset(buffer, 0, sizeof(buffer));
        
        // 读取客户端发来的数据
        // read() 返回值:
        //   > 0 → 读到的字节数
        //   = 0 → 客户端正常关闭连接
        //   < 0 → 读取出错
        int bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
        
        if (bytes_read < 0) {
            std::cerr << "读取数据出错!" << std::endl;
            break;
        }
        
        if (bytes_read == 0) {
            std::cout << "客户端断开连接" << std::endl;
            break;
        }
        
        // 打印收到的数据
        std::cout << "[收到] " << buffer;
        
        // 原样返回给客户端
        int bytes_written = write(client_fd, buffer, bytes_read);
        if (bytes_written < 0) {
            std::cerr << "发送数据出错!" << std::endl;
            break;
        }
        std::cout << "[已回显] " << bytes_written << " 字节" << std::endl;
    }

    // ============================================================
    // 步骤6: 清理 —— 用完记得关
    // ============================================================
    close(client_fd);
    close(server_fd);
    std::cout << "服务器已关闭" << std::endl;
    
    return 0;
}
