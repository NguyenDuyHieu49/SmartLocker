#pragma once
#include "../../IScene.h"

class SceneSupport : public IScene {
public:
    SceneSupport();
    void enter() override;
    void update() override;
    void exit() override;
};
