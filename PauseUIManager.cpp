#include "PauseUIManager.hpp"
#include "NoteRecorder.hpp"
#include "SaberRecorder.hpp"
#include "main.hpp"
#include <cstring>
#include "UnityEngine/RectTransform.hpp"
#include "UnityEngine/Resources.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/UI/Image.hpp"
#include "GlobalNamespace/PauseMenuManager.hpp"
#include "GlobalNamespace/GameplayCoreInstaller.hpp"
#include "GlobalNamespace/GameplayCoreSceneSetupData.hpp"
#include "HMUI/ImageView.hpp"
#include "bsml/shared/Helpers/utilities.hpp"
#include "assets.hpp"

DEFINE_TYPE(IForgor, PauseUIManager);

static UnityEngine::Sprite* LoadSprite(const unsigned char* data, unsigned int size) {
    ArrayW<uint8_t> bytes(size);
    std::memcpy(bytes.begin(), data, size);
    return BSML::Utilities::LoadSpriteRaw(bytes);
}

void IForgor::PauseUIManager::OnEnable() {
    pauseUIInstance = this;
    try {
        CreateUIElements();
    } catch (...) {
        _ready = false;
        IForgor::Logger.error("Could not create the pause menu UI");
    }
}

void IForgor::PauseUIManager::CreateUIElements() {
    spr_bloq = LoadSprite(Assets::bloq_png, Assets::bloq_png_size);
    spr_slider_bloq = LoadSprite(Assets::slider_png, Assets::slider_png_size);
    spr_arrow = LoadSprite(Assets::arrow_png, Assets::arrow_png_size);
    spr_dot = LoadSprite(Assets::dot_png, Assets::dot_png_size);
    spr_slider_dot = LoadSprite(Assets::slider_dots_png, Assets::slider_dots_png_size);
    spr_cut_arrow = LoadSprite(Assets::cut_arrow_png, Assets::cut_arrow_png_size);
    spr_saber_bg = LoadSprite(Assets::saber_bg_png, Assets::saber_bg_png_size);
    spr_saber_fg = LoadSprite(Assets::saber_fg_png, Assets::saber_fg_png_size);

    if (_colorScheme == nullptr) {
        auto installers = UnityEngine::Resources::FindObjectsOfTypeAll<GlobalNamespace::GameplayCoreInstaller*>();
        if (installers.size() > 0 && installers[0]->_sceneSetupData)
            _colorScheme = installers[0]->_sceneSetupData->colorScheme;
    }
    if (_colorScheme == nullptr) { IForgor::Logger.error("Color scheme not found"); return; }

    if (_pauseCanvasTransform == nullptr) {
        auto managers = UnityEngine::Resources::FindObjectsOfTypeAll<GlobalNamespace::PauseMenuManager*>();
        if (managers.size() == 0) { IForgor::Logger.error("PauseMenuManager not found"); return; }
        auto wrapper = managers[0]->get_transform()->Find("Wrapper");
        auto menuWrapper = wrapper ? wrapper->Find("MenuWrapper") : nullptr;
        auto canvas = menuWrapper ? menuWrapper->Find("Canvas") : nullptr;
        if (!canvas) { IForgor::Logger.error("Pause menu canvas not found"); return; }
        _pauseCanvasTransform = canvas;
    }

    // Reuse the pause menu's own rounded sprite for the background, if it can be found
    UnityEngine::Sprite* roundRect = nullptr;
    auto mainBar = _pauseCanvasTransform->Find("MainBar");
    auto levelBar = mainBar ? mainBar->Find("LevelBarSimple") : nullptr;
    auto bg = levelBar ? levelBar->Find("BG") : nullptr;
    if (bg) {
        auto bgImage = bg->GetComponent<HMUI::ImageView*>();
        if (bgImage) roundRect = bgImage->get_sprite();
    }

    for (auto m : UnityEngine::Resources::FindObjectsOfTypeAll<UnityEngine::Material*>()) {
        if (static_cast<std::string>(m->get_name()) == "UINoGlow") { mat_UINoGlow = m; break; }
    }

    UnityEngine::RectTransform* uiContainer = UnityEngine::GameObject::New_ctor("IFUIContainer")->AddComponent<UnityEngine::RectTransform*>();
    uiContainer->SetParent(_pauseCanvasTransform, false);
    uiContainer->set_localScale(UnityEngine::Vector3::get_one());
    uiContainer->set_localPosition(UnityEngine::Vector3::get_zero());
    uiContainer->set_sizeDelta(UnityEngine::Vector2(3.0f, 10.0f));

    HMUI::ImageView* background = UnityEngine::GameObject::New_ctor("IFUIBackground")->AddComponent<HMUI::ImageView*>();
    background->get_transform()->SetParent(uiContainer->get_transform(), false);
    background->get_rectTransform()->set_localScale(UnityEngine::Vector3(1.0f, 1.0f, 1.0f));
    background->get_rectTransform()->set_localPosition(UnityEngine::Vector3(0.0f, 14.0f, 0.0f));
    background->get_rectTransform()->set_sizeDelta(UnityEngine::Vector2(40.0f, 10.0f));
    if (roundRect) {
        background->set_sprite(roundRect);
        background->set_type(UnityEngine::UI::Image::Type::Sliced);
    }
    background->set_color(UnityEngine::Color(0.125f, 0.125f, 0.125f, 0.75f));
    if (mat_UINoGlow) background->set_material(mat_UINoGlow);
    background->_skew = 0.18f;
    background->SetAllDirty();

    groupA = UnityEngine::GameObject::New_ctor("IFUIBloq_TypeA")->AddComponent<UIGroup*>();
    groupB = UnityEngine::GameObject::New_ctor("IFUIBloq_TypeB")->AddComponent<UIGroup*>();

    groupA->Initialize();
    groupB->Initialize();
    groupA->SetNoteColor(_colorScheme->get_saberAColor());
    groupB->SetNoteColor(_colorScheme->get_saberBColor());
    groupA->SetSaberColor(_colorScheme->get_saberAColor());
    groupB->SetSaberColor(_colorScheme->get_saberBColor());
    groupA->SetSaberXPosition(-9.0f);
    groupB->SetSaberXPosition(9.0f);
    groupA->get_transform()->SetParent(background->get_transform(), false);
    groupB->get_transform()->SetParent(background->get_transform(), false);
    groupA->get_transform()->set_localPosition(UnityEngine::Vector3(-5.0f, 0.0f, 0.0f));
    groupB->get_transform()->set_localPosition(UnityEngine::Vector3(5.0f, 0.0f, 0.0f));
    _ready = true;
}

void IForgor::PauseUIManager::OnPause() {
    if (!_ready || !groupA || !groupB || !_colorScheme || !noteRecorderInstance || !saberRecorderInstance) return;

    auto leftColor = _colorScheme->get_saberAColor();
    auto rightColor = _colorScheme->get_saberBColor();

    if (noteRecorderInstance->noteAData != nullptr) {
        if (_groupANullified) groupA->SetNoteColor(leftColor);
        _groupANullified = false;
        groupA->SetNoteData(noteRecorderInstance->noteAData);
    } else {
        groupA->SetNoteColor(UnityEngine::Color::get_gray());
        _groupANullified = true;
    }
    if (noteRecorderInstance->noteBData != nullptr) {
        if (_groupBNullified) groupB->SetNoteColor(rightColor);
        _groupBNullified = false;
        groupB->SetNoteData(noteRecorderInstance->noteBData);
    } else {
        groupB->SetNoteColor(UnityEngine::Color::get_gray());
        _groupBNullified = true;
    }

    groupA->SetNoteCutInfo(noteRecorderInstance->noteACutInfo);
    groupB->SetNoteCutInfo(noteRecorderInstance->noteBCutInfo);

    saberRecorderInstance->RecordSaberAngles();
    groupA->SetSaberAngle(saberRecorderInstance->saberAAngle);
    groupB->SetSaberAngle(saberRecorderInstance->saberBAngle);
}
