#include <string>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdexcept>
#include <iostream>
#include "Socket.h"

Socket::Socket()
{
	sockfd = socket(AF_INET, SOCK_STREAM, 0);
	if (sockfd == -1)
	{
		perror("socket errror");
	}
	int opt = 1;
	setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
}

Socket::~Socket()
{
	if (sockfd > 0)
	{
		close(sockfd);
	}
}

void Socket::initSockaddr(sockaddr& addr, unsigned int port, std::string ip)
{
	sockaddr_in& addr_in = (sockaddr_in&)addr;
	addr_in.sin_family = AF_INET;
	addr_in.sin_port = htons(port);
	addr_in.sin_addr.s_addr = inet_addr(ip.c_str());
}

int Socket::listenSocket(int fd, unsigned int port)
{
	sockaddr addr;
	initSockaddr(addr, port, "0.0.0.0");

	int ret = bind(fd, &addr, sizeof(addr));
	if (ret == -1)
	{
		perror("bind error");
		return -1;
	}
	ret = listen(fd, 100);
	if (ret == -1)
	{
		perror("listen error");
		return -1;
	}
	return 0;
}

int Socket::acceptSocket(int fd, sockaddr& addr)
{
	socklen_t len = sizeof(addr);
	int confd = accept(fd, &addr, &len);
	if (confd == -1)
	{
		perror("accept error");
		return -1;
	}
	return confd;
}

int Socket::connectSocket(int fd, unsigned int port, std::string ip)
{
	sockaddr addr;
	initSockaddr(addr, port, ip);
	socklen_t len = sizeof(addr);
	int ret = connect(fd, &addr, len);
	if (ret == -1)
	{
		perror("connect error");
		return -1;
	}
	return 0;
}

int Socket::readn(int fd, char* buf, int len)
{
	int readBytes = 0;
	int size = len;
	char* ptr = buf;
	while (size)
	{
		readBytes = read(fd, ptr, size);
		if (readBytes == -1)
		{
			if (errno == EINTR)
			{
				readBytes = 0; // 被中断则重试
			}
			else if (errno == EAGAIN || errno == EWOULDBLOCK)
			{
				// 内核缓冲区已无数据可读，直接退出循环，返回当前已读取的字节数
				break;
			}
			else
			{
				perror("fail read");
				return -1;
			}
		}
		else if (readBytes == 0)
		{
			std::cout << "对方断开链接...\n";
			return -1;
		}
		ptr += readBytes;
		size -= readBytes;
	}
	return len - size;
}

int Socket::writen(int fd, const char* buf, int len)
{
	int writeBytes = 0;
	int size = len;
	const char* ptr = buf;
	while (size)
	{
		writeBytes = write(fd, ptr, size);
		if (writeBytes <= 0)
		{
			if (writeBytes < 0 && errno == EINTR)
			{
				writeBytes = 0;
			}
			else
			{
				perror("fail write");
				return -1;
			}
		}

		ptr += writeBytes;
		size -= writeBytes;
	}
	return len - size;
}

int Socket::recvSocket(int fd, std::string& buf, Type& t)
{
	Header header;
	int ret = readn(fd, reinterpret_cast<char*>(&header), sizeof(header));
	if (ret <= 0)
	{
		std::cout << "对方断开链接......\n";
		return -1;
	}

	t = static_cast<Type>(ntohs(header.type));
	int size = static_cast<int>(ntohl(header.len));

	buf.resize(size);
	ret = readn(fd, &buf[0], size);
	if(ret <= 0)
	{
		std::cout << "对方断开链接......\n";
		return -1;
	}
	return ret;
}

int Socket::sendSocket(int fd, std::string& buf, int len, Type t)
{
	Header head;
	head.type = htons(static_cast<uint16_t>(t));
	head.len = htonl(static_cast<uint32_t>(len));

	std::string packet;
	packet.resize(sizeof(Header) + len);

	std::memcpy(&packet[0], &head, sizeof(Header));
	std::memcpy(&packet[sizeof(Header)], buf.data(), len);
	int ret = writen(fd, packet.data(), packet.size());
	if (ret == -1)
	{
		return -1;
	}

	return ret;
}

