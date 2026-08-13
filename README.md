# AI Companion Server

一个基于 C++ 开发的多用户 AI 陪伴聊天服务器。

项目目标是构建一个具有**长期记忆、情绪状态、用户画像能力**的智能陪伴系统，通过大语言模型实现自然对话。

当前版本实现了：

- TCP 长连接通信
- 多客户端并发处理
- 用户数据持久化
- 聊天上下文记忆
- LLM API 接入
- 好感度与情绪状态系统
- 基于线程池的任务调度


---

项目架构

                 Client
                   |
                   |
             TCP Socket
                   |
                   |
          +----------------+
          |  AI Server     |
          +----------------+
             |      |
             |      |
          SQLite   LLM API
             |
             |
        用户信息/聊天记忆

整体流程：
用户消息

    ↓

Client

    ↓

Server

    ↓

解析用户身份(wxid)

    ↓

读取用户数据与历史记忆

    ↓

调用 LLM

    ↓

更新用户状态

    ↓

返回 AI 回复
---

核心功能
1. 多用户聊天服务器

服务器基于 Linux Socket 实现：

- TCP 长连接
- epoll IO 多路复用
- 非阻塞 Socket
- 心跳检测


服务器启动后监听端口：8888


客户端连接后保持长连接通信。

2. 用户数据管理
使用 SQLite 保存用户信息。
用户数据：
sql
users
wxid：用户唯一标识
affection：用户好感度
mood：当前情绪状态


3. 长期聊天记忆
系统保存用户历史聊天记录：
sql
memories

id
wxid
role
content
create_at
AI 回复时：
读取历史消息

        ↓

构建 Prompt

        ↓

发送给 LLM

实现类似：
"记住用户之前说过的话"的长期记忆能力。

---

4. LLM 接入
目前接入大语言模型 API。
支持：

- Prompt 人设控制
- JSON 格式输出
- 多轮上下文


AI 回复包含：

```json
{
    "replies":[
        "你好呀",
        "今天过得怎么样"
    ],

    "affection_change":2,

    "new_mood":"开心"
}

```


通过模型输出：

- 回复内容
- 好感度变化
- 当前情绪


---
5. 用户情绪系统
系统维护：
用户状态
好感度 affection
当前心情 mood
根据状态动态调整 AI 人设。


例如：

高好感：更加亲密、主动
低好感：更加冷淡、需要互动
---

6. 多线程任务处理
服务器使用线程池处理客户端请求。
线程池结构：
Task Queue

      |

Worker Thread

      |

Execute Task
避免单线程阻塞。

---

# 技术栈
Programming Language
- C++17
Network
- Linux Socket
- TCP
- epoll
Concurrency
- std::thread
- mutex
- condition_variable
- ThreadPool
Database
- SQLite3
AI
- LLM API
- HTTP Client
- JSON
hird Party
- cpp-httplib
- nlohmann/json


---
 项目目录
AICompanion

│
├── Client
│   ├── Client.cpp
│   └── Client.h
│
├── Server
│   ├── Server.cpp
│   └── Server.h
│
├── Socket
│   ├── Socket.cpp
│   └── Socket.h
│
├── Database
│   ├── DBManager.cpp
│   └── DBManager.h
│
├── LLM
│   ├── LLMrequest.cpp
│   └── LLMrequest.h
│
├── ThreadPool
│   ├── ThreadPool.cpp
│   └── ThreadPool.h
│
└── main.cpp
编译环境
推荐环境：
Ubuntu 22.04+
g++ 11+
C++17
依赖：
sqlite3
OpenSSL
pthread
---
编译运行
编译
bash
g++ *.cpp \
-o AICompanion \
-lsqlite3 \
-lpthread \
lssl \
lcrypto
启动服务器
bash
./AICompanion

服务器启动：
服务器启动，监听端口:8888
启动客户端
bash
./Client
输入：
你好
即可进行聊天。
---

# 当前版本不足


目前版本：

- 客户端仍为测试客户端
- 消息协议较简单
- 缺少真实 IM 接入
- 缺少语音交互
- 缺少机器人端部署
