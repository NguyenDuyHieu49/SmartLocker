#include "SceneAdminAuth.h"

SceneAdminAuth::SceneAdminAuth() {
    // pseudo
}

void SceneAdminAuth::enter() {
    // pseudo: hiển thị giao diện yêu cầu nhập mã PIN kỹ thuật viên qua bàn phím 4x4
}

void SceneAdminAuth::update() {
    // pseudo: đọc phím từ KeypadDriver 4x4 và đối chiếu mã PIN admin:
    // - Đúng mã -> chuyển sang SceneHome (Dashboard kỹ thuật) hoặc SceneSettings
    // - Sai mã -> thông báo sai và trở về SceneMainMenu
}

void SceneAdminAuth::exit() {
    // pseudo: xóa bộ đệm PIN admin
}
