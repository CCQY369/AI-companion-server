#pragma once
#include <string>
#include <arpa/inet.h>
enum Type
{
	Heart = 0,
	Message=1
};

struct Header
{
	uint16_t type;    // 消息类型
	uint32_t len;     // 包体字节数
};

class Socket
{
private:
	int sockfd;
public:
	Socket();
	~Socket();
	void initSockaddr(sockaddr& addr, unsigned int port, std::string ip);
	int listenSocket(int fd, unsigned int port);
	int acceptSocket(int fd, sockaddr& addr);
	int connectSocket(int fd, unsigned int port, std::string ip);
	int readn(int fd, char* buf, int len);
	int writen(int fd, const char* buf, int len);
	int recvSocket(int fd, std::string& buf,Type& t);
	int sendSocket(int fd, std::string& buf, int len, Type t);
	int get_fd() { return sockfd; }
};

