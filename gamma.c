#ifndef __gnuc_va_list
#define __gnuc_va_list va_list
#endif

#include <stdio.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/ioctl.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>

int main() {
    int fd = -1;
    uint32_t *crtcs = NULL;
    uint16_t *r = NULL, *g = NULL, *b = NULL;
    int exit_code = 0;

    // 1. Open Device
    fd = open("/dev/dri/card0", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror("Failed to open /dev/dri/card0");
        return 1;
    }

    // 2. Get Resources
    struct drm_mode_card_res res = {0};
    if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0) {
        perror("GETRESOURCES (count) failed");
        exit_code = 1; goto cleanup;
    }

    if (res.count_crtcs == 0) {
        fprintf(stderr, "No CRTCs found\n");
        exit_code = 1; goto cleanup;
    }

    crtcs = malloc(res.count_crtcs * sizeof(uint32_t));
    if (!crtcs) {
        perror("Malloc failed for CRTCs");
        exit_code = 1; goto cleanup;
    }

    res.crtc_id_ptr = (uintptr_t)crtcs;
    // Reset other counts to 0 so the kernel only fills the CRTC array
    res.count_fbs = res.count_connectors = res.count_encoders = 0;

    if (ioctl(fd, DRM_IOCTL_MODE_GETRESOURCES, &res) < 0) {
        perror("GETRESOURCES (data) failed");
        exit_code = 1; goto cleanup;
    }

    // 3. Get Specific CRTC Info
    struct drm_mode_crtc crtc = { .crtc_id = crtcs[0] };
    if (ioctl(fd, DRM_IOCTL_MODE_GETCRTC, &crtc) < 0) {
        perror("GETCRTC failed");
        exit_code = 1; goto cleanup;
    }

    int size = (crtc.gamma_size > 0) ? crtc.gamma_size : 256;

    // 4. Allocate and Fill LUTs
    r = malloc(size * sizeof(uint16_t));
    g = malloc(size * sizeof(uint16_t));
    b = malloc(size * sizeof(uint16_t));

    if (!r || !g || !b) {
        perror("Malloc failed for LUT");
        exit_code = 1; goto cleanup;
    }

    for (int i = 0; i < size; i++) {
        uint16_t val = (i * 65535) / (size - 1);
        r[i] = val;              // 100% Red
        g[i] = (uint16_t)(val * 0.77); // 77% Green
        b[i] = (uint16_t)(val * 0.56); // 56% Blue
    }

    struct drm_mode_crtc_lut lut = {
        .crtc_id = crtcs[0],
        .gamma_size = size,
        .red = (uintptr_t)r,
        .green = (uintptr_t)g,
        .blue = (uintptr_t)b,
    };

    if (ioctl(fd, DRM_IOCTL_MODE_SETGAMMA, &lut) < 0) {
        perror("SETGAMMA failed");
        exit_code = 1;
    }

cleanup:
    // Final validation: Free all resources if they were allocated
    if (crtcs) free(crtcs);
    if (r) free(r);
    if (g) free(g);
    if (b) free(b);
    if (fd >= 0) close(fd);
    
    return exit_code;
}
