#include <iostream>
#include <string>
#include "Client.h"

int main()
{
	Client client;

	// 连接本地 8888 端口的服务器
	if (!client.connectServer("127.0.0.1", 8888))
	{
		return -1;
	}

	std::cout << "输入消息并按回车发送 (输入 exit 退出): \n";
	std::string input;
	while (std::cin >> input)
	{
		if (input == "exit")
		{
			break;
		}
		client.sendMsg(input);
	}

	client.stop();
	return 0;
}