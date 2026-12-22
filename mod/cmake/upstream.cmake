# BASS (bass.h, bass.lib, bass.dll) y los recursos del mod (ChaosMod/) no están en este repo:
# se bajan del commit del original del que sale esta edición.
include(FetchContent)

FetchContent_Declare(chaosmod_upstream
    GIT_REPOSITORY https://github.com/gta-chaos-mod/Trilogy-ASI-Script.git
    GIT_TAG 7697f82eaf4c27705a77920493304d1c2c8b0722
    SOURCE_SUBDIR no-se-compila
)
FetchContent_MakeAvailable(chaosmod_upstream)
