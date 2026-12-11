#pragma once

#include <libplacebo/colorspace.h>
#include <libplacebo/vulkan.h>

inline pl_tex_params plVkOffscreenRenderTargetParams(pl_tex target)
{
    pl_tex_params params = {};
    params.w = target->params.w;
    params.h = target->params.h;
    params.format = target->params.format;
    params.renderable = true;
    params.blit_src = true;
    // libplacebo clears letterbox borders with a blit-destination operation,
    // even though the finished image is only copied out of this texture.
    params.blit_dst = true;
    return params;
}

// Mailbox already waits for a display opportunity and replaces stale queued
// images instead of tearing. It can therefore satisfy a protected latch
// request without adding the controller's software spacing floor. Immediate
// and FIFO cannot provide this fallback: Immediate may tear, while FIFO can
// accumulate queued frames.
inline bool plVkPersistentPresentModeProvidesLatchProtection(
    VkPresentModeKHR mode)
{
    return mode == VK_PRESENT_MODE_MAILBOX_KHR;
}

// Returns the colorspace to hint to libplacebo's swapchain for a given source.
//
// Untagged SDR sources (PyroWave carries no colour metadata, so SDR frames
// arrive with unknown primaries and transfer) must not be forwarded as-is.
// libplacebo only selects VK_COLOR_SPACE_PASS_THROUGH_EXT when the hinted
// transfer is unknown, and its PASS_THROUGH hint path recreates the swapchain
// immediately and then waits without a timeout for every present fence of the
// retired swapchain. Under the Gamescope WSI layer that wait does not finish
// after an HDR10 -> PASS_THROUGH switch, so the render thread blocks forever.
// Hint the BT.709 SDR space that the source is rendered as instead, which
// selects an ordinary SDR surface (BT709_NONLINEAR where offered, otherwise
// SRGB_NONLINEAR), never PASS_THROUGH.
inline pl_color_space plVkSwapchainColorspaceHint(const pl_color_space& source)
{
    pl_color_space hint = source;
    if (pl_color_transfer_is_hdr(hint.transfer)) {
        return hint;
    }
    if (hint.primaries == PL_COLOR_PRIM_UNKNOWN) {
        hint.primaries = PL_COLOR_PRIM_BT_709;
    }
    if (hint.transfer == PL_COLOR_TRC_UNKNOWN) {
        hint.transfer = PL_COLOR_TRC_BT_1886;
    }
    return hint;
}
