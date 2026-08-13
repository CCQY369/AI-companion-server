#include "LLMrequese.h"
#include "httplib.h"
#include "json.hpp"
#include <iostream>
#include <queue>

using json = nlohmann::json;

LLMClient::LLMClient(const std::string& apiKey, const std::string& host, const std::string& model)
    : m_apiKey(apiKey), m_host(host), m_model(model)
{
}
std::string LLMClient::setPrompt(int curaffection,const std::string& curmood)
{
    std::string prompt =
        "你是一个温柔体贴、性格略带可爱的引导型恋人，正在微信上和男友聊天。\n"
        "【当前状态】\n"
        "- 对男友的好感度: " + std::to_string(curaffection) + "/100\n"
        "- 你当前的心情: " + curmood + "\n\n"
        "【回复规则】\n"
        "1. 说话自然口语化，多用短句和语气词，严禁像 AI 客服。\n"
        "2. 请根据当前好感度和心情来调整语气和回答内容长度（如好感度低时表达委屈或冷淡，内容短，好感度高时撒娇或热情，内容长）。\n"
        "3. 模仿微信真实打字习惯，每次回复请控制在 3 条短句以内，每条短句不超过 15 个字。\n"
        "4.  必须且只能返回合法的 JSON 对象，确保 JSON 格式完整闭合，严禁截断。格式如下：\n"
        "{\n"
        "  \"replies\": [\"第一句短语\", \"第二句短语\", \"第三句短语\"],\n"
        "  \"affection_change\": 数值(-5到5之间),\n"
        "  \"new_mood\": \"心情状态\"\n"
        "}";
    return prompt;
}

LLMResponse LLMClient::chat(std::queue<std::pair<std::string, std::string>> memory,
                            int curaffection,
                            const std::string& curmood)
{
    LLMResponse response;
    response.replies = { "宝宝，我刚才信号不太好", "你刚才说什么呀？" };;
    response.affection_change = 0;
    response.new_mood = curmood;
    try
    {
        httplib::SSLClient cli(m_host);
        cli.set_connection_timeout(5, 0); // 5 秒连接超时
        cli.set_read_timeout(30, 0);       // 30 秒读取超时

        httplib::Headers hearder =
        {
            {"Authorization","Bearer " + m_apiKey},
        {"Content-Type","application/json"}
        };

        json body;
        body["model"] = m_model;
        json messages = json::array();
        messages.push_back({ {"role", "system"}, {"content", setPrompt(curaffection,curmood)} });

        while (!memory.empty())
        {
            auto [role, content] = memory.front();
            memory.pop();

            messages.push_back({
                {"role", role},
                {"content", content}
                });
        }
        body["messages"] = messages;
        body["temperature"] = 0.7;
        body["response_format"] = { {"type", "json_object"} };
        /*json body = {
            {"model",m_model},
            {"messages",json::array({
                 {{"role","system"},{"content",m_systemPrompt}},
                 {{"role","user"},{"content",userMsg}}
                 })
            },
            {"temperature", 0.7}
        };*/

        if (auto res = cli.Post("/v1/chat/completions", hearder, body.dump(), "application/json"))
        {

            if (res->status == 200)
            {
                json j_res = json::parse(res->body);
                if(j_res.contains("choices")&&!j_res["choices"].empty())
                {
                    std::string raw_content = j_res["choices"][0]["message"]["content"];

                    std::cout << "[LLM Raw Content]: " << raw_content << std::endl;

                    json ai_json = json::parse(raw_content);

                    if (ai_json.contains("replies") && ai_json["replies"].is_array())
                    {
                        response.replies.clear();
                        for (const auto& msg : ai_json["replies"])
                        {
                            if (msg.is_string()) response.replies.push_back(msg.get<std::string>());
                        }
                    }
                    if (ai_json.contains("affection_change")) response.affection_change = ai_json["affection_change"];
                    if (ai_json.contains("new_mood")) response.new_mood = ai_json["new_mood"];
                }
            }
            else
            {
                std::cerr << "[LLM API 错误] HTTP 状态码: " << res->status << " 响应体: " << res->body << std::endl;
            }
        }
        else
        {
            std::cerr << "[LLM API 错误] 网络连接超时或请求失败！" << std::endl;
        }


    }
    catch (const std::exception& e)
    {
        std::cerr << "[LLM异常]" << e.what() << std::endl;
    }

	return response;
}
