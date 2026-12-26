#pragma once
#include "../../IScene.h"

class SceneBoxDetail : public IScene {
public:
    SceneBoxDetail();
    void enter() override;
    void update() override;
    void exit() override;
};
