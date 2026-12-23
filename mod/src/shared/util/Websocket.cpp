#include "Websocket.h"

#include "util/Config.h"
#include "util/EffectHandler.h"
#include "util/EffectDatabase.h"
#include "util/KickClient.h"

#include <random>

std::string
Websocket::GetWebsocketURL ()
{
    return CONFIG_CC_ENABLED ? CC_WEBSOCKET_URL : GetGUIWebsocketURL ();
}

std::string
Websocket::GetGUIWebsocketURL ()
{
    std::string url ("ws://localhost:");
    url.append (std::to_string (GUI_WEBSOCKET_PORT));

    return url;
}

void
Websocket::Setup ()
{
    ix::initNetSystem ();

    wsClient.setUrl (GetWebsocketURL ());

    wsClient.setOnMessageCallback (
        [] (const ix::WebSocketMessagePtr &msg)
        {
            if (msg->type == ix::WebSocketMessageType::Message)
            {
                CallFunction (msg->str);
                // std::cout << "received message: " << msg->str << std::endl;
                // std::cout << "> " << std::flush;
            }
            else if (msg->type == ix::WebSocketMessageType::Open)
            {
                // std::cout << "Connection established" << std::endl;
                // std::cout << "> " << std::flush;
            }
            else if (msg->type == ix::WebSocketMessageType::Error)
            {
                // std::cout << "Connection error: " << msg->errorInfo.reason <<
                // std::endl; std::cout << "> " << std::flush;
            }
        });

    wsClient.start ();
}

bool
Websocket::IsClientConnected ()
{
    return wsClient.getReadyState () == ix::ReadyState::Open;
}

bool
Websocket::IsClientConnectingOrConnected ()
{
    if (IsClientConnected ()) return true;

    return wsClient.getReadyState () == ix::ReadyState::Connecting;
}

void
Websocket::ReconnectClient ()
{
    // Sin cortar primero, sigue conectado a la dirección anterior
    wsClient.stop ();

    Setup ();
}

void
Websocket::CallFunction (std::string text)
{
    // Empty try-catch to make sure the game doesn't crash if we get invalid
    // JSON data that can't be parsed
    try
    {
        auto json = nlohmann::json::parse (text);

        if (json.value ("IsCrowdControl", false) && CONFIG_CC_ENABLED)
        {
            int type = json.at ("type");
            int id   = json.at ("id");

            // Request Type 1 == Start
            if (type != 1) return;

            std::string effectID = json.at ("effectID");
            std::string name     = json.value ("name", effectID);

            int         duration = json.value ("realDuration", 1000 * 30);
            std::string viewer   = json.value ("viewer", "The Crowd");

            // Mods
            json["crowdControlID"] = id;
            json["displayName"]    = name;
            json["subtext"]        = viewer;
            json["duration"]       = duration;

            EffectHandler::HandleFunction (json);
        }
        else
        {
            std::string type = json.at ("type");

            if (type == "time")
            {
                auto data = json.at ("data");

                int         remaining = data.at ("remaining");
                int         cooldown  = data.at ("cooldown");
                std::string mode      = data.at ("mode");

                DrawHelper::UpdateCooldown (remaining, cooldown, mode);
            }
            else if (type == "votes")
            {
                auto data = json.at ("data");

                std::vector<std::string> effects = data.at ("effects");
                std::vector<std::string> effectIDs = data.at ("effectIDs");
                std::vector<int>         votes   = data.at ("votes");
                eVoteChoice pickedChoice         = data.at ("pickedChoice");

                // La app manda countKick=false cuando cuenta ella (si no, se
                // contarían dos veces). La GUI vieja no lo manda: cuenta el mod.
                KickClient::SetCounting(data.value("countKick", true));
                KickClient::SetCurrentEffects(effects);
                KickClient::SetCurrentEffectIDs(effectIDs);

                if (KickClient::IsCounting()) {
                    const auto& kickVotes = KickClient::GetVotes();
                    for(size_t i=0; i<3 && i<votes.size() && i<kickVotes.size(); i++) {
                        votes[i] += kickVotes[i];
                    }
                }

                DrawVoting::UpdateVotes (effects, votes, pickedChoice);
            }
            else if (type == "pick_winner")
            {
                auto data = json.at ("data");
                int duration = data.at ("duration");

                const auto kickVotes   = KickClient::GetVotes();
                const auto effectIDs   = KickClient::GetCurrentEffectIDs();
                const auto effectNames = KickClient::GetCurrentEffects();

                // Las más votadas entre las opciones que existen; el empate se sortea
                std::vector<int> best;
                for (size_t i = 0; i < kickVotes.size() && i < effectIDs.size() && i < effectNames.size(); i++) {
                    if (effectIDs[i].empty()) continue;
                    if (!best.empty() && kickVotes[i] < kickVotes[best[0]]) continue;
                    if (!best.empty() && kickVotes[i] > kickVotes[best[0]]) best.clear();
                    best.push_back((int)i);
                }

                if (!best.empty()) {
                    static std::mt19937 rng{std::random_device{}()};
                    std::uniform_int_distribution<size_t> pick(0, best.size() - 1);
                    const int winnerIndex = best[pick(rng)];

                    std::string winnerId = effectIDs[winnerIndex];
                    std::string winnerName = effectNames[winnerIndex];

                    // En la votación el nombre lleva el número de la opción: «2. Lluvia»
                    const std::string number = std::to_string(winnerIndex + 1) + ". ";
                    if (winnerName.starts_with(number)) winnerName.erase(0, number.size());

                    // La app manda la duración de cada opción, según su gravedad
                    if (data.contains("durations") && winnerIndex < (int)data["durations"].size())
                        duration = data["durations"][winnerIndex];

                    nlohmann::json effectData;
                    effectData["effectID"] = winnerId;
                    effectData["duration"] = duration;
                    // Vacío si la votación en el juego está apagada: queda el nombre del catálogo
                    if (!winnerName.empty()) effectData["displayName"] = winnerName;
                    effectData["subtext"] = "Chat de Kick";
                    
                    EffectHandler::HandleFunction(effectData);

                    DrawVoting::UpdateVotes (effectNames, kickVotes, (eVoteChoice)(1 << winnerIndex));
                }

                KickClient::ResetVotes();
            }
            else if (type == "effect")
            {
                auto data = json.at ("data");

                EffectHandler::HandleFunction (data);
            }
        }
    }
    catch (...)
    {
        // Wrong JSON data received, do nothing
    }
}

void
Websocket::SendWebsocketMessage (nlohmann::json json)
{
    wsClient.send (json.dump ());
}

void
Websocket::SendCrowdControlResponse (int effectID, int status)
{
    nlohmann::json json;

    json["id"]     = effectID;
    json["status"] = status;

    SendWebsocketMessage (json);
}
