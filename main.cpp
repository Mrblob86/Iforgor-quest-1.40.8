#include "main.hpp"
#include "NoteRecorder.hpp"
#include "SaberRecorder.hpp"
#include "UIGroup.hpp"
#include "PauseUIManager.hpp"

#include "custom-types/shared/register.hpp"
#include "UnityEngine/GameObject.hpp"
#include "GlobalNamespace/ScoreController.hpp"
#include "GlobalNamespace/NoteController.hpp"
#include "GlobalNamespace/GameSongController.hpp"
#include "GlobalNamespace/GamePause.hpp"

static modloader::ModInfo modInfo{MOD_ID, VERSION, 0};

MAKE_HOOK_MATCH(GameSongController_StartSong, &GlobalNamespace::GameSongController::StartSong, void, GlobalNamespace::GameSongController* self, float songTimeOffset) {
    GameSongController_StartSong(self, songTimeOffset);

    auto s = UnityEngine::GameObject::New_ctor("IFSaberRecorder")->AddComponent<IForgor::SaberRecorder*>();
    auto n = UnityEngine::GameObject::New_ctor("IFNoteRecorder")->AddComponent<IForgor::NoteRecorder*>();
    auto p = UnityEngine::GameObject::New_ctor("IFPauseUIManager")->AddComponent<IForgor::PauseUIManager*>();

    pauseUIInstance = p;
    saberRecorderInstance = s;
    noteRecorderInstance = n;
}

MAKE_HOOK_MATCH(ScoreController_HandleNoteWasCut, &GlobalNamespace::ScoreController::HandleNoteWasCut, void, GlobalNamespace::ScoreController* self, GlobalNamespace::NoteController* noteController, ByRef<GlobalNamespace::NoteCutInfo> noteCutInfo) {
    ScoreController_HandleNoteWasCut(self, noteController, noteCutInfo);
    if (noteRecorderInstance && noteController) noteRecorderInstance->OnNoteWasCut(noteController->noteData, noteCutInfo.heldRef);
}

MAKE_HOOK_MATCH(ScoreController_HandleNoteWasMissed, &GlobalNamespace::ScoreController::HandleNoteWasMissed, void, GlobalNamespace::ScoreController* self, GlobalNamespace::NoteController* noteController) {
    ScoreController_HandleNoteWasMissed(self, noteController);
    if (noteRecorderInstance && noteController) noteRecorderInstance->OnNoteWasMissed(noteController->noteData);
}

MAKE_HOOK_MATCH(GamePause_Resume, &GlobalNamespace::GamePause::Resume, void, GlobalNamespace::GamePause* self) {
    GamePause_Resume(self);
    if (pauseUIInstance) pauseUIInstance->OnPause();
}

MAKE_HOOK_MATCH(GamePause_Pause, &GlobalNamespace::GamePause::Pause, void, GlobalNamespace::GamePause* self) {
    GamePause_Pause(self);
    if (pauseUIInstance) pauseUIInstance->OnPause();
}

extern "C" __attribute__((visibility("default"))) void setup(CModInfo* info) {
    *info = modInfo.to_c();
    Paper::Logger::RegisterFileContextId(MOD_ID);
}

extern "C" __attribute__((visibility("default"))) void late_load() {
    il2cpp_functions::Init();
    custom_types::Register::AutoRegister();

    INSTALL_HOOK(IForgor::Logger, GameSongController_StartSong);
    INSTALL_HOOK(IForgor::Logger, ScoreController_HandleNoteWasCut);
    INSTALL_HOOK(IForgor::Logger, ScoreController_HandleNoteWasMissed);
    INSTALL_HOOK(IForgor::Logger, GamePause_Resume);
    INSTALL_HOOK(IForgor::Logger, GamePause_Pause);
}
