#pragma once
#include <string>
#include <queue>
#include <vector>
#include <sqlite3.h>
#include <mutex>
struct UserData
{
	std::string wxid;
	int affection = 50;
	std::string mood = "平静";
};
class DBManager
{
private:
	sqlite3* m_db = nullptr;
	std::mutex m_mutex;
public:
	DBManager() = default;
	~DBManager();

	bool init(const std::string& dbPath = "companion.db");

	UserData getUser(const std::string& wxid);

	bool updateUser(const std::string& wxid, int affection, const std::string& mood);

	bool addMemory(const std::string& wxid, const std::string& role, const std::string& content);

	std::queue<std::pair<std::string, std::string>> getMemory(const std::string& wxid, int limit = 20);
};

