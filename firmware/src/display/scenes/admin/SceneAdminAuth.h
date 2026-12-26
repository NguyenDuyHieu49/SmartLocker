#pragma once
#include "../../IScene.h"

class SceneAdminAuth : public IScene {
public:
    SceneAdminAuth();
    void enter() override;
    void update() override;
    void exit() override;
};
