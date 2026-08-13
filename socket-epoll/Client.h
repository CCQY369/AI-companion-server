#pragma once
#include <string>
#include <thread>
#include <atomic>
#include "Socket.h"

class Client
{
private:
	Socket m_socket;                  // 底层套接字对象
	std::atomic<bool> m_running{ false }; // 客户端运行状态标记
	std::thread m_heartbeatThread;    // 定时心跳线程
	std::thread m_recvThread;         // 接收服务端数据线程

private:
	// 心跳线程入口函数
	void heartbeatWorker();
	// 接收线程入口函数
	void recvWorker();

public:
	Client();
	~Client();

	// 连接服务器
	bool connectServer(const std::string& ip, unsigned short port);

	// 发送普通业务消息
	void sendMsg(const std::string& msg);

	// 停止并释放资源
	void stop();
};