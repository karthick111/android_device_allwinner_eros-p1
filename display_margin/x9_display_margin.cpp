#include <vendor/display/config/1.0/IDisplayConfig.h>

#include <android/hardware/hidl_handle.h>
#include <hidl/HidlSupport.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using android::sp;
using android::hardware::Return;
using android::hardware::Void;
using vendor::display::config::V1_0::IDisplayConfig;
using vendor::display::config::V1_0::ScreenMargin;

static void usage(const char *name) {
    fprintf(stderr, "usage: %s get | set <left> <right> <top> <bottom>\n", name);
}

int main(int argc, char **argv) {
    if (argc != 2 && argc != 6) {
        usage(argv[0]);
        return 2;
    }
    sp<IDisplayConfig> service = IDisplayConfig::getService();
    if (service == nullptr) {
        fprintf(stderr, "display config service unavailable\n");
        return 1;
    }
    if (argc == 2 && !strcmp(argv[1], "get")) {
        ScreenMargin margin{};
        bool called = false;
        Return<void> result = service->getScreenMargin(0, [&](const ScreenMargin &value) {
            margin = value;
            called = true;
        });
        if (!result.isOk() || !called) return 1;
        printf("%u %u %u %u\n", margin.left, margin.right, margin.top, margin.bottom);
        return 0;
    }
    if (argc != 6 || strcmp(argv[1], "set")) {
        usage(argv[0]);
        return 2;
    }
    ScreenMargin margin{
        static_cast<uint32_t>(strtoul(argv[2], nullptr, 10)),
        static_cast<uint32_t>(strtoul(argv[3], nullptr, 10)),
        static_cast<uint32_t>(strtoul(argv[4], nullptr, 10)),
        static_cast<uint32_t>(strtoul(argv[5], nullptr, 10)),
    };
    Return<void> result = service->setScreenMargin(0, margin);
    return result.isOk() ? 0 : 1;
}
