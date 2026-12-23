#include "KickClient.h"
#include "Config.h"
#include "GenericUtil.h"
#include "DrawVoting.h"
#include "EffectHandler.h"
#include "Websocket.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <mutex>

// Solo se llama con ChatroomId configurado. Al pasar 1 MB, el archivo empieza de nuevo.
static std::mutex logMutex;
static void KickLog(const std::string& msg) {
    std::lock_guard<std::mutex> lock(logMutex);
    std::error_code error;
    const auto size = std::filesystem::file_size("kick_log.txt", error);
    const bool full = !error && size > 1024 * 1024;
    std::ofstream out("kick_log.txt", full ? std::ios::trunc : std::ios::app);
    if(out.is_open()) {
        out << msg << std::endl;
        out.close();
    }
}

void KickClient::Setup()
{
    int id = CONFIG("Kick.ChatroomId", 0);
    if (id <= 0) return;

    chatroomId = std::to_string(id);
    KickLog("[KickClient] Connecting with chatroom ID: " + chatroomId);

    ConnectToPusher();
}

void KickClient::ConnectToPusher()
{
    std::string wsUrl = "wss://ws-us2.pusher.com/app/34bf7a0ff419a2a775b9?protocol=7&client=js&version=7.4.0";
    webSocket.setUrl(wsUrl);
    
    webSocket.setOnMessageCallback(&KickClient::OnMessage);
    webSocket.start();
    KickLog("[KickClient] webSocket.start() called.");
}

static std::mutex dataMutex;

void KickClient::OnMessage(const ix::WebSocketMessagePtr& msg)
{
    if (msg->type == ix::WebSocketMessageType::Open)
    {
        KickLog("[KickClient] Connected to Pusher.");
        
        // Subscribe to the chatroom for messages
        nlohmann::json subscribeMsg;
        subscribeMsg["event"] = "pusher:subscribe";
        subscribeMsg["data"]["auth"] = "";
        subscribeMsg["data"]["channel"] = "chatrooms." + chatroomId + ".v2";
        
        webSocket.send(subscribeMsg.dump());

        // Subscribe to the chatroom for rewards/events
        nlohmann::json subscribeRewardsMsg;
        subscribeRewardsMsg["event"] = "pusher:subscribe";
        subscribeRewardsMsg["data"]["auth"] = "";
        subscribeRewardsMsg["data"]["channel"] = "chatroom_" + chatroomId;
        
        webSocket.send(subscribeRewardsMsg.dump());

        KickLog("[KickClient] Sent subscribe messages.");
    }
    else if (msg->type == ix::WebSocketMessageType::Message)
    {
        try {
            auto json = nlohmann::json::parse(msg->str);
            if (json.contains("event") && json["event"] == "App\\Events\\ChatMessageEvent") {
                std::string dataStr = json["data"].get<std::string>();
                auto dataJson = nlohmann::json::parse(dataStr);
                
                std::string content = dataJson["content"].get<std::string>();
                std::string sender = dataJson["sender"]["username"].get<std::string>();
                
                ProcessChatMessage(sender, content);
            }
            else if (json.contains("event") && json["event"] == "RewardRedeemedEvent") {
                std::string dataStr = json["data"].get<std::string>();
                auto dataJson = nlohmann::json::parse(dataStr);
                
                std::string title = dataJson["reward_title"].get<std::string>();
                KickLog("[KickClient] Parsed RewardRedeemedEvent. Reward: " + title);
                
                if (title == "Rapid Fire" && counting) {
                    nlohmann::json msg;
                    msg["type"] = "rapid_fire";
                    Websocket::SendWebsocketMessage(msg);
                    KickLog("[KickClient] Sent rapid_fire to C# GUI");
                }
            }
        } catch (...) {
            // Sin el detalle: el error de lectura puede citar texto del chat
            KickLog("[KickClient] JSON parse error.");
        }
    }
    else if (msg->type == ix::WebSocketMessageType::Error)
    {
        KickLog("[KickClient] Error: " + msg->errorInfo.reason);
    }
}

void KickClient::ProcessChatMessage(const std::string& sender, const std::string& message)
{
    // A simple numeric vote counter
    int voteIndex = -1;
    // Trim string to be safe
    std::string trimmed = message;
    trimmed.erase(0, trimmed.find_first_not_of(" \t\r\n"));
    trimmed.erase(trimmed.find_last_not_of(" \t\r\n") + 1);

    if (trimmed == "1") {
        voteIndex = 0;
    } else if (trimmed == "2") {
        voteIndex = 1;
    } else if (trimmed == "3") {
        voteIndex = 2;
    }

    if (voteIndex != -1 && counting) {
        std::lock_guard<std::mutex> lock(dataMutex);
        // Opción vacía: hay menos de 3 efectos habilitados
        if (voteIndex >= (int)currentEffectIDs.size() || currentEffectIDs[voteIndex].empty()) return;
        if (voters.find(sender) != voters.end()) {
            return;
        }
        voters.insert(sender);

        currentVotes[voteIndex]++;
        // Update the UI immediately with our local Kick votes
        // Note: The GUI might overwrite this with its own 0,0,0, but we re-apply ours
        DrawVoting::UpdateVotes(currentEffects, currentVotes, eVoteChoice::UNDETERMINED);
    }
}

void KickClient::SetCounting(bool enabled)
{
    if (counting.exchange(enabled) != enabled) ResetVotes();
}

bool KickClient::IsCounting()
{
    return counting;
}

// Los escribe el hilo de la app y los lee el de Kick: siempre con dataMutex y devolviendo copias
void KickClient::SetCurrentEffects(const std::vector<std::string>& effects)
{
    std::lock_guard<std::mutex> lock(dataMutex);
    currentEffects = effects;
}

std::vector<std::string> KickClient::GetCurrentEffects()
{
    std::lock_guard<std::mutex> lock(dataMutex);
    return currentEffects;
}

void KickClient::SetCurrentEffectIDs(const std::vector<std::string>& effectIDs)
{
    bool changed;
    {
        std::lock_guard<std::mutex> lock(dataMutex);
        changed = effectIDs != currentEffectIDs;
        currentEffectIDs = effectIDs;
    }
    // Opciones nuevas, votación nueva: no arrastrar votos de la anterior (ResetVotes toma el lock)
    if (changed) ResetVotes();
}

std::vector<std::string> KickClient::GetCurrentEffectIDs()
{
    std::lock_guard<std::mutex> lock(dataMutex);
    return currentEffectIDs;
}

std::vector<int> KickClient::GetVotes()
{
    std::lock_guard<std::mutex> lock(dataMutex);
    return currentVotes;
}

void KickClient::ResetVotes()
{
    std::lock_guard<std::mutex> lock(dataMutex);
    currentVotes = {0, 0, 0};
    voters.clear();
}
