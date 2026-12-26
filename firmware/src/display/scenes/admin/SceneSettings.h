#pragma once
#include "../../IScene.h"

class SceneSettings : public IScene {
public:
    SceneSettings();
    void enter() override;
    void update() override;
    void exit() override;
};
