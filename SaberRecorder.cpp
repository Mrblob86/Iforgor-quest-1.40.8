#include "SaberRecorder.hpp"
#include <cmath>
#include "UnityEngine/Resources.hpp"
#include "GlobalNamespace/SaberManager.hpp"
#include "UnityEngine/Vector3.hpp"

DEFINE_TYPE(IForgor, SaberRecorder);

void IForgor::SaberRecorder::Start() {
    auto managers = UnityEngine::Resources::FindObjectsOfTypeAll<GlobalNamespace::SaberManager*>();
    if (managers.size() == 0) return;
    _saberA = managers[0]->leftSaber;
    _saberB = managers[0]->rightSaber;
}

void IForgor::SaberRecorder::RecordSaberAngles() {
    if (_saberA) RecordSaberAngle(_saberA);
    if (_saberB) RecordSaberAngle(_saberB);
}

void IForgor::SaberRecorder::RecordSaberAngle(GlobalNamespace::Saber* saber) {
    if (!saber) return;
    auto top = saber->get_saberBladeTopPos();
    auto bottom = saber->get_saberBladeBottomPos();
    float angle = std::atan2(top.y - bottom.y, top.x - bottom.x) * 57.29578f;
    if (saber->get_saberType() == GlobalNamespace::SaberType::SaberA) saberAAngle = angle;
    if (saber->get_saberType() == GlobalNamespace::SaberType::SaberB) saberBAngle = angle;
}
