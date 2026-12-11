#include "../../app/streaming/video/ffmpeg-renderers/plvkswapchain.h"

#include <cstdio>
namespace {
int failures = 0;

void expect(bool condition, const char* message)
{
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        ++failures;
    }
}
}

int main()
{
    expect(plVkPersistentPresentModeProvidesLatchProtection(
               VK_PRESENT_MODE_MAILBOX_KHR),
           "persistent Mailbox must provide latch protection without a software floor");
    expect(!plVkPersistentPresentModeProvidesLatchProtection(
               VK_PRESENT_MODE_IMMEDIATE_KHR),
           "persistent Immediate must retain software spacing");
    expect(!plVkPersistentPresentModeProvidesLatchProtection(
               VK_PRESENT_MODE_FIFO_KHR),
           "persistent FIFO must not claim adaptive latch protection");

    {
        const pl_color_space untagged = {};
        const pl_color_space hint = plVkSwapchainColorspaceHint(untagged);
        expect(hint.transfer != PL_COLOR_TRC_UNKNOWN,
               "untagged SDR must not hint an unknown transfer (selects PASS_THROUGH)");
        expect(hint.primaries == PL_COLOR_PRIM_BT_709 && hint.transfer == PL_COLOR_TRC_BT_1886,
               "untagged SDR must hint BT.709 / BT.1886");
    }
    {
        const pl_color_space hint = plVkSwapchainColorspaceHint(pl_color_space_hdr10);
        expect(pl_color_space_equal(&hint, &pl_color_space_hdr10),
               "HDR10 sources must be hinted unchanged");
    }
    {
        const pl_color_space hint = plVkSwapchainColorspaceHint(pl_color_space_srgb);
        expect(pl_color_space_equal(&hint, &pl_color_space_srgb),
               "tagged SDR sources must be hinted unchanged");
    }

    return failures ? 1 : 0;
}
