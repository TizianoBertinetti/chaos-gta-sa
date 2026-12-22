#pragma once

#include <atomic>
#include <string>
#include <vector>
#include <ixwebsocket/IXWebSocket.h>

#include <unordered_set>

class KickClient
{
private:
    static inline ix::WebSocket webSocket;
    static inline std::string chatroomId = "";

    static inline std::vector<std::string> currentEffects = {"Effect 1", "Effect 2", "Effect 3"};
    static inline std::vector<std::string> currentEffectIDs = {"", "", ""};
    static inline std::vector<int> currentVotes = {0, 0, 0};
    static inline std::unordered_set<std::string> voters;
    // Con la app, los votos los cuenta la app salvo que pida lo contrario
    static inline std::atomic<bool> counting = false;

    static void ConnectToPusher();
    static void OnMessage(const ix::WebSocketMessagePtr& msg);
    static void ProcessChatMessage(const std::string& sender, const std::string& message);

public:
    static void Setup();

    static void SetCounting(bool enabled);
    static bool IsCounting();
    
    // Allows updating the effect names from the GUI
    static void SetCurrentEffects(const std::vector<std::string>& effects);
    static void SetCurrentEffectIDs(const std::vector<std::string>& ids);
    static std::vector<std::string> GetCurrentEffectIDs();
    static std::vector<std::string> GetCurrentEffects();
    static std::vector<int> GetVotes();
    static void ResetVotes();
};
