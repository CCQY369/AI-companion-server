#pragma once
#define CPPHTTPLIB_OPENSSL_SUPPORT // 启用 OpenSSL 选项
#include <string>
#include <queue>

struct LLMResponse
{
    std::vector<std::string> replies;            // 伴侣回复的内容
    int affection_change = 0;     // 好感度变化量 (-5 ~ +5)
    std::string new_mood;         // 最新心情
};

class LLMClient
{
private:
    std::string m_apiKey;
    std::string m_host;
    std::string m_model;
public:
    LLMClient(const std::string& apiKey,
        const std::string& host = "api.deepseek.com",
        const std::string& model = "deepseek-chat");
    ~LLMClient() = default;

    // 动态修改人设 Prompt
    std::string setPrompt(int curaffection,const std::string& curmood);

    // 与大模型对话（由线程池的工作线程同步调用）
    LLMResponse chat(std::queue<std::pair<std::string, std::string>> memory, int curaffection, const std::string& curmood);
};