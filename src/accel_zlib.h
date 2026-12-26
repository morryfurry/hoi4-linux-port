// accel_zlib.h — zlib-ng 无缝桥（Linux 侧对应原项目第 11 项：zlib-ng 压缩与哈希桥接）。
// 实现在 host exe 的 zlib 入口打内联钩子，把 crc32/adler32 与 deflate/inflate 全套
// 流式接口转发给 libz-ng.so.2；z_stream(112B) 与 zng_stream(104B) ABI 不同，
// 中间通过 ZBox 做字段级同步，调用方持有的 z_stream 布局完全不变。
#pragma once
#include <cstdint>

namespace lp {

struct ZlibBridgeOptions {
    bool hash = true;    // crc32 / crc32_z / adler32 / adler32_z / *_combine
    bool stream = true;  // deflateInit/2/deflate/End/Reset/Bound/Params/Dictionary/Copy/Pending/Prime/Tune + inflate 全套
};

// 打开 libz-ng.so.2，解析 zng_* 符号，在宿主模块已导出的 zlib 入口装钩。
// 返回实际装上的钩子数；0 表示不可用（无 libz-ng 或宿主未导出 zlib）。
int InitZlibBridge(const ZlibBridgeOptions& opt);
bool ZlibNgLoaded();
uint64_t ZlibBridgeTotalHits();
void ZlibBridgeDumpHits();
void ZlibBridgeResetForTest();

}  // namespace lp
