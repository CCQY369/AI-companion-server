#include "DBManager.h"
#include <iostream>
DBManager::~DBManager()
{
	if (m_db)
	{
		sqlite3_close(m_db);
		m_db = nullptr;
	}
}
bool DBManager::init(const std::string& dbPath)
{
	std::unique_lock<std::mutex>lock(m_mutex);
	if (sqlite3_open(dbPath.c_str(), &m_db) != SQLITE_OK)
	{
		std::cerr << "SQLite 错误，无法打开数据库：" << sqlite3_errmsg(m_db) << std::endl;
		return false;
	}
	const char* usersSQL =
		"create table if not exists users("
		"wxid TEXT PRIMARY KEY,affection INTEGER DEFAULT 50,mood TEXT DEFAULT '平静');";
	const char* memorySQL =
		"create table if not exists memories("
		"id INTEGER PRIMARY KEY AUTOINCREMENT,"
		"wxid TEXT NOT NULL,"
		"role TEXT NOT NULL,"
		"content TEXT NOT NULL,"
		"create_at DATETIME DEFAULT CURRENT_TIMESTAMP);";

	char* errmsg = nullptr;
	if (sqlite3_exec(m_db, usersSQL, nullptr, nullptr, &errmsg) != SQLITE_OK)
	{
		std::cerr << "SQL建表失败：" << errmsg << std::endl;
		return false;
	}

	if (sqlite3_exec(m_db, memorySQL, nullptr, nullptr, &errmsg) != SQLITE_OK)
	{
		std::cerr << "SQL建表失败：" << errmsg << std::endl;
		return false;
	}
	return true;
}

UserData DBManager::getUser(const std::string& wxid)
{
	std::unique_lock<std::mutex>lock(m_mutex);
	UserData user;
	user.wxid = wxid;

	std::string sql = "select affection, mood from users where wxid=?;";
	sqlite3_stmt* stmt = nullptr;

	if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
	{
		sqlite3_bind_text(stmt, 1, wxid.c_str(), -1, SQLITE_STATIC);

		if (sqlite3_step(stmt) == SQLITE_ROW)
		{
			user.affection = sqlite3_column_int(stmt, 0);
			user.mood = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
		}
		else {
			sqlite3_finalize(stmt);
			std::string insertSQL = "insert into users (wxid,affection,mood) values (?,50,'平静');";
			if (sqlite3_prepare_v2(m_db, insertSQL.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
			{
				sqlite3_bind_text(stmt, 1, wxid.c_str(), -1, SQLITE_STATIC);
				sqlite3_step(stmt);
			}
		}
	}

	sqlite3_finalize(stmt);
	return user;
}

bool DBManager::updateUser(const std::string& wxid, int affection, const std::string& mood)
{
	std::unique_lock<std::mutex>lock(m_mutex);
	std::string sql = "update users set affection = ?, mood = ? where wxid = ?;";
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)return false;

	sqlite3_bind_int(stmt, 1, affection);
	sqlite3_bind_text(stmt, 2, mood.c_str(), -1, SQLITE_STATIC);
	sqlite3_bind_text(stmt, 3, wxid.c_str(), -1, SQLITE_STATIC);


	bool success = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);

	return success;
}

bool DBManager::addMemory(const std::string& wxid, const std::string& role, const std::string& content)
{
	std::unique_lock<std::mutex>lock(m_mutex);
	std::string sql = "insert into memories (wxid,role,content) values (?,?,?);";
	sqlite3_stmt* stmt;

	if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK)return false;

	sqlite3_bind_text(stmt, 1, wxid.c_str(), -1, SQLITE_STATIC);
	sqlite3_bind_text(stmt, 2, role.c_str(), -1, SQLITE_STATIC);
	sqlite3_bind_text(stmt, 3, content.c_str(), -1, SQLITE_STATIC);

	bool success = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return success;
}

std::queue<std::pair<std::string, std::string>> DBManager::getMemory(const std::string& wxid, int limit)
{
	std::unique_lock<std::mutex>lock(m_mutex);
	std::string sql = "select role, content from memories where wxid=? order by id desc limit ?;";
	sqlite3_stmt* stmt;
	std::vector<std::pair<std::string, std::string>>temp;
	if (sqlite3_prepare_v2(m_db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK)
	{
		sqlite3_bind_text(stmt, 1, wxid.c_str(), -1, SQLITE_STATIC);
		sqlite3_bind_int(stmt, 2, limit);
		while (sqlite3_step(stmt) == SQLITE_ROW)
		{
			std::string role = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
			std::string content = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
			temp.push_back({ role,content });
		}
	}
	sqlite3_finalize(stmt);
	std::queue<std::pair<std::string, std::string>>memory;
	for (auto it = temp.rbegin(); it != temp.rend(); ++it)memory.push(*it);
	return memory;
}
