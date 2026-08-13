#pragma once
#include <unordered_map>
#include <queue>
#include <memory>
#include <mutex>
#include <string>
#include <sys/epoll.h>
#include <fcntl.h>
#include "Socket.h"
#include "ThreadPool.h"
#include "LLMrequese.h"
#include "DBManager.h"
#include "json.hpp"
#include <fstream>

#define MAX_MEMORY 20

using json = nlohmann::json;


struct ClientInfo
{
	int fd;
	std::string ip;
	unsigned int port;
	int heart;
};
class Server
{
private:
	LLMClient m_LLMClient;
	Socket m_server;
	DBManager m_db;
	std::string m_apiKey;
	int fd;
	unsigned int port = 8888;
	std::unordered_map<int, std::shared_ptr<ClientInfo>>m_clients;
	std::mutex client_mutex;
	int epfd;
private:
	bool loadConfig(const std::string& configPath);
	void setnoblock(int fd);
	void addepoll(int fd, uint32_t events);
	void modepoll(int fd, uint32_t events);
public:
	Server();
	~Server();

	void start();
	void addClient(int fd, unsigned int port, std::string ip);
	void removeClient(int fd);
	void parserecvMessage(int cfd);
	void heartbeat();
};

