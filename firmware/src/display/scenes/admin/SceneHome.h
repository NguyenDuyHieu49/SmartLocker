#pragma once
#include "../../IScene.h"

class SceneHome : public IScene {
public:
    SceneHome();
    void enter() override;
    void update() override;
    void exit() override;
};
