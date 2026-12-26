// accel_render.h — GLX 交换节流（Linux 侧对应原项目第 13 项：恒定 60 FPS 帧率治理）。
// 抢占 glXGetProcAddressARB / glXGetProcAddress：把 glXSwapInterval* 强制为指定间隔
// （默认 0 = 关垂直同步），并把 glXSwapBuffers 包一层 60 FPS 节拍器。
#pragma once

namespace lp {

struct RenderAccelOptions {
    bool force_swap_interval = true;
    int swap_interval = 0;  // 0 = 关垂直同步
    int fps_cap = 60;       // <=0 表示不节流
};

void InitRenderAccel(const RenderAccelOptions& opt);
bool RenderAccelEnabled();
unsigned long long RenderFrameCount();

}  // namespace lp
