#include <unistd.h>
#include <iostream>
#include <vector>
#include <algorithm>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include "ThreadPool.h"
#include "Server.h"


bool Server::loadConfig(const std::string& configPath)
{
	std::ifstream f(configPath);
	if (!f.is_open())
	{
		std::cerr << "无法打开配置文件: " << configPath << "，请确保根目录下存在 config.json！" << std::endl;
		return false;
	}

	try
	{
		json j = json::parse(f);
		if (j.contains("api_key") && j["api_key"].is_string())
		{
			m_apiKey = j["api_key"].get<std::string>();
		}
		return true;
	}
	catch (const std::exception& e)
	{
		std::cerr << "解析配置文件失败: " << e.what() << std::endl;
		return false;
	}
}

void Server::setnoblock(int fd)
{
	int flags = fcntl(fd, F_GETFL, 0);
	fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

void Server::addepoll(int fd, uint32_t events)
{
	epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;
	epoll_ctl(epfd, EPOLL_CTL_ADD, fd, &ev);
}

void Server::modepoll(int fd, uint32_t events)
{
	epoll_event ev;
	ev.events = events;
	ev.data.fd = fd;
	epoll_ctl(epfd, EPOLL_CTL_MOD, fd, &ev);
}

Server::Server():m_LLMClient([]() {
	std::ifstream f("config.json");
	if (!f.is_open())
	{
		std::cerr << "无法打开配置文件 config.json！" << std::endl;
		exit(1);
	}
	try
	{
		auto j = json::parse(f);
		return j.value("api_key", "");
	}
	catch (const std::exception& e)
	{
		std::cerr << "解析配置失败: " << e.what() << std::endl;
		exit(1);
	}
	}())
{
	if (!m_db.init("companion.db"))
	{
		std::cerr << "数据库初始化失败，程序即将退出！" << std::endl;
		exit(1);
	}

	m_server.listenSocket(m_server.get_fd(), this->port);
	setnoblock(m_server.get_fd());

	epfd = epoll_create1(0);
	addepoll(m_server.get_fd(), EPOLLIN);

	std::thread t1 = std::thread(&Server::heartbeat, this);
	t1.detach();
}

Server::~Server()
{
	if (epfd != -1)
	{
		close(epfd);
	}
}

void Server::start()
{
	std::cout << "服务器启动，监听端口: " << this->port << std::endl;

	epoll_event ev[1024];
	ThreadPool m_pool(16);
	while (true)
	{
		int num = epoll_wait(epfd, ev, 1024, -1);
		if (num < 0)
		{
			if (errno == EINTR) continue; // 收到信号中断则继续
			break;
		}
		for (int i = 0; i < num; i++)
		{
			int ev_fd = ev[i].data.fd;
			if (ev_fd == m_server.get_fd())
			{
				while (true)
				{
					sockaddr_in clientAddr;
					int cfd = m_server.acceptSocket(m_server.get_fd(), (sockaddr&)clientAddr);
					if (cfd < 0)
					{
						// 在非阻塞监听套接字下，EAGAIN / EWOULDBLOCK 表示当前积压连接已全部处理完
						if (errno == EAGAIN || errno == EWOULDBLOCK) break;
						break;
					}

					std::string ip = inet_ntoa(clientAddr.sin_addr);
					unsigned short port = ntohs(clientAddr.sin_port);

					addClient(cfd, port, ip);
				}
			}
			else
			{
				try
				{
					m_pool.enqueue([this, ev_fd]() {
						parserecvMessage(ev_fd);
						});
				}
				catch (const std::exception& e)
				{
					std::cout << "线程池已停止，不再处理新任务: " << e.what() << std::endl;
					break; 
				}
			}
		}
	}
}

void Server::addClient(int fd, unsigned int port, std::string ip)
{
	setnoblock(fd);
	std::unique_lock<std::mutex>lock(client_mutex);
	auto client = std::make_shared<ClientInfo>();
	client->fd = fd;
	client->ip = ip;
	client->port = port;
	client->heart = 0;
	m_clients[fd] = client;
	addepoll(fd, EPOLLIN | EPOLLET | EPOLLONESHOT);
}

void Server::removeClient(int fd)
{
	{
		std::unique_lock<std::mutex>lock(client_mutex);
		if (m_clients.erase(fd) == 0) {
			return; 
		}
	}
	epoll_ctl(epfd, EPOLL_CTL_DEL, fd, nullptr);
	close(fd);
}

void Server::parserecvMessage(int cfd)
{
	
	std::string msg;
	Type t;

	int ret = m_server.recvSocket(cfd, msg, t);
	if (ret <= 0)
	{
		std::cout << "客户端 fd= " << cfd << " 读取异常或断开链接.....\n";
		removeClient(cfd);
		return;
	}
	std::shared_ptr<ClientInfo> client;
	{
		std::unique_lock<std::mutex> lock(client_mutex);
		auto it = m_clients.find(cfd);
		if (it == m_clients.end()) return; // 客户端已被剔除，直接返回
		client = it->second;
		client->heart = 0; // 重置心跳计数
	}
	modepoll(cfd, EPOLLIN | EPOLLET | EPOLLONESHOT);

	if (t == Heart)
	{

		std::cout << "收到客户端 fd= " << cfd << "的心跳数据\n";
		std::string res = "我已收到你的心跳数据\n";
		m_server.sendSocket(cfd, res, res.size(), Heart);
	}
	else
	{
		std::string wxid = "default_user";
		std::string usermsg = msg;
		try
		{
			auto j = json::parse(msg);

		
			if (j.contains("wxid") && j["wxid"].is_string())
			{
				wxid = j["wxid"].get<std::string>();
			}	
			if (j.contains("msg") && j["msg"].is_string())
			{
				usermsg = j["msg"].get<std::string>();
			}
		}
		catch (const std::exception& e)
		{
			// 当接收到的消息不是 JSON 格式（如客户端直接发送纯文本）时，触发降级逻辑：
			// 保留默认的 wxid，并直接将原始 msg 赋值给 usermsg 处理，避免程序崩溃。
		}
		std::cout << "收到客户端 fd= " << cfd << "内容：" << msg << std::endl;
		UserData user = m_db.getUser(wxid);
		auto history = m_db.getMemory(wxid, MAX_MEMORY);

		m_db.addMemory(wxid, "user", usermsg);
		history.push({ "user",usermsg });

		LLMResponse llmres = m_LLMClient.chat(history, user.affection, user.mood);
		int newaffection = std::max(0, std::min(100, user.affection + llmres.affection_change));
		m_db.updateUser(wxid, newaffection, llmres.new_mood);
		std::string full_reply_memory = "";

		for (size_t i = 0; i < llmres.replies.size(); ++i)
		{
			std::string sub_msg = llmres.replies[i];

			// 模拟打字延迟：基础延迟 500ms + 每个字 80ms 延时，更加逼真
			int typing_delay_ms = 200 + static_cast<int>(sub_msg.length() * 30);
			std::this_thread::sleep_for(std::chrono::milliseconds(typing_delay_ms));

			// 发送给客户端[cite: 5]
			m_server.sendSocket(cfd, sub_msg, sub_msg.size(), Message);

			// 拼接记录
			full_reply_memory += sub_msg + (i == llmres.replies.size() - 1 ? "" : " ");
		}

		// 数据库存入合并后的完整回复作为上下文记忆[cite: 5]
		m_db.addMemory(wxid, "assistant", full_reply_memory);

		std::cout << "[LLM 多条回复] wxid=" << wxid
			<< " | 条数: " << llmres.replies.size()
			<< " | 内容: " << full_reply_memory
			<< " | 好感度: " << newaffection
			<< " | 心情: " << llmres.new_mood << std::endl;
	}
}

void Server::heartbeat()
{
	while (true)
	{
		std::vector<int>timeoutfds;

		{
			std::unique_lock<std::mutex> lock(client_mutex);
			for (auto& [fd, client] : m_clients)
			{
				std::cout << "收到客户端 fd=" << fd << " 的心跳:" << client->heart << "\n";
				client->heart++;
				if (client->heart > 5)
				{
					std::cout << "客户端 fd=" << fd << " 心跳超时，强行断开！\n";
					timeoutfds.push_back(fd);
				}
			}
		}

		for (int fd : timeoutfds)
		{
			removeClient(fd);
		}

		sleep(3);
	}
}

