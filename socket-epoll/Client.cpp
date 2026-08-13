#include <iostream>
#include <chrono>
#include <unistd.h>
#include "Client.h"

Client::Client() : m_running(false)
{
}

Client::~Client()
{
	stop();
}

bool Client::connectServer(const std::string& ip, unsigned short port)
{
	int ret = m_socket.connectSocket(m_socket.get_fd(), port, ip);
	if (ret == -1)
	{
		std::cout << "连接服务器 " << ip << ":" << port << " 失败！\n";
		return false;
	}

	m_running = true;

	// 启动接收线程和心跳发送线程
	m_recvThread = std::thread(&Client::recvWorker, this);
	m_heartbeatThread = std::thread(&Client::heartbeatWorker, this);

	std::cout << "成功连接到服务器: " << ip << ":" << port << "\n";
	return true;
}

void Client::sendMsg(const std::string& msg)
{
	if (!m_running)
	{
		std::cout << "客户端未连接或已断开，无法发送消息。\n";
		return;
	}

	std::string buf = msg;
	m_socket.sendSocket(m_socket.get_fd(), buf, buf.size(), Type::Message);
}

void Client::heartbeatWorker()
{
	while (m_running)
	{
		// 每 3 秒发送一次心跳包
		std::this_thread::sleep_for(std::chrono::seconds(3));
		if (!m_running) break;

		std::string heartPing = "ping";
		int ret = m_socket.sendSocket(m_socket.get_fd(), heartPing, heartPing.size(), Type::Heart);
		if (ret == -1)
		{
			std::cout << "发送心跳包失败，连接可能已断开...\n";
			m_running = false;
			break;
		}
	}
}

void Client::recvWorker()
{
	while (m_running)
	{
		std::string buf;
		Type t;

		// 阻塞等待接收服务器回复
		int ret = m_socket.recvSocket(m_socket.get_fd(), buf, t);
		if (ret <= 0)
		{
			if (m_running)
			{
				std::cout << "服务器已断开连接或接收发生错误！\n";
				m_running = false;
			}
			break;
		}

		if (t == Type::Heart)
		{
			//std::cout << "[收到服务端心跳回应]: " << buf;
		}
		else if (t == Type::Message)
		{
			std::cout << "[ta]: " << buf << std::endl;
		}
	}
}

void Client::stop()
{
	if (!m_running && !m_recvThread.joinable() && !m_heartbeatThread.joinable())
	{
		return;
	}

	m_running = false;

	// 安全安全回收线程
	if (m_heartbeatThread.joinable())
	{
		m_heartbeatThread.join();
	}
	if (m_recvThread.joinable())
	{
		m_recvThread.join();
	}

	std::cout << "客户端已安全关闭。\n";
}