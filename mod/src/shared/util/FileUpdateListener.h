#pragma once

#include "util/Config.h"
#include "util/EffectHandler.h"
#include "util/Websocket.h"

#include <efsw/efsw.hpp>

class FileUpdateListener : public efsw::FileWatchListener
{
public:
    void
    handleFileAction (efsw::WatchID watchid, const std::string &dir,
                      const std::string &filename, efsw::Action action,
                      std::string oldFilename) override
    {
        if (action != efsw::Actions::Modified) return;
        if (filename != Config::GetConfigFilename ()) return;

        bool        previousCCMode          = CONFIG_CC_ENABLED;
        std::string previousGUIWebsocketURL = Websocket::GetGUIWebsocketURL ();

        Config::ReloadConfig ();

        if (previousCCMode != CONFIG_CC_ENABLED
            || previousGUIWebsocketURL != Websocket::GetGUIWebsocketURL ())
            Websocket::ReconnectClient ();

        EffectHandler::QueueInfoSound ();
    }
};