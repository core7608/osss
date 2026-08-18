/* Aura OS — aura-splash: the silent boot splash. GPL-3.0-or-later.
 *
 * Runs in the initramfs before the compositor exists. Draws the Aura
 * wordmark and a progress bar directly into the EFI framebuffer via
 * /dev/fb0 (simplefb) using the compositor's own software rasterizer —
 * no Plymouth, no text mode, no kernel messages on the display
 * (docs/ARCHITECTURE.md §3.2).
 *
 *   aura-splash                     # draw on /dev/fb0
 *   aura-splash --to-bmp out.bmp    # render offscreen (tests, boot assets)
 *
 * The same program doubles as the boot-asset generator: the shipped
 * splash image is our own drawing, never a third-party asset.
 */
#define _GNU_SOURCE
#include <fcntl.h>
#include <linux/fb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "draw.h"

static AuraColor C_BG = { 0x0F, 0x0E, 0x0D, 255 };      /* near-black */
static AuraColor C_ACCENT = { 0xFF, 0x84, 0x0A, 255 };  /* Aura blue  */
static AuraColor C_TEXT = { 0xF7, 0xF5, 0xF5, 255 };
static AuraColor C_DIM = { 0x6B, 0x68, 0x64, 255 };

/* Draw the splash frame into a BGRA buffer. */
static void render_frame(AuraColor *pix, int w, int h, int progress)
{
    int cw, iy;
    char pct[16];

    draw_clear(pix, w, h, C_BG);

    /* wordmark */
    cw = text_width("Aura", 5);
    draw_text(pix, w, h, (w - cw) / 2, h / 2 - 70, "Aura", 5, C_TEXT);
    cw = text_width("OS", 2);
    draw_text(pix, w, h, (w - cw) / 2, h / 2 - 6, "OS", 2, C_ACCENT);

    /* progress bar */
    iy = h / 2 + 44;
    draw_rounded_rect(pix, w, h, w / 2 - 150, iy, 300, 6, 3, C_DIM);
    if (progress > 0) {
        int fill = 300 * progress / 100;
        if (fill < 6)
            fill = 6;
        draw_rounded_rect(pix, w, h, w / 2 - 150, iy, fill, 6, 3, C_ACCENT);
    }
    snprintf(pct, sizeof(pct), "starting %d%%", progress);
    cw = text_width(pct, 1);
    draw_text(pix, w, h, (w - cw) / 2, iy + 14, pct, 1, C_DIM);
}

/* --- BMP writer (24-bit BGR, bottom-up, row-padded) ------------------- */

static void write_bmp(const char *path, AuraColor *pix, int w, int h)
{
    FILE *f = fopen(path, "wb");
    int rowsz = (w * 3 + 3) & ~3;
    int imgsz = rowsz * h;
    uint8_t hdr[54] = { 0 };
    int y;

    if (!f) {
        perror("aura-splash: cannot write bmp");
        exit(1);
    }
    {
        uint32_t filesz = (uint32_t)(54 + imgsz);
        hdr[0] = 'B';
        hdr[1] = 'M';
        hdr[2] = filesz & 0xff;
        hdr[3] = (filesz >> 8) & 0xff;
        hdr[4] = (filesz >> 16) & 0xff;
        hdr[5] = (filesz >> 24) & 0xff;
    }
    hdr[10] = 54;
    hdr[14] = 40;
    hdr[18] = w & 0xff; hdr[19] = (w >> 8) & 0xff;
    hdr[20] = (w >> 16) & 0xff; hdr[21] = (w >> 24) & 0xff;
    hdr[22] = h & 0xff; hdr[23] = (h >> 8) & 0xff;
    hdr[24] = (h >> 16) & 0xff; hdr[25] = (h >> 24) & 0xff;
    hdr[26] = 1;
    hdr[28] = 24;
    hdr[34] = imgsz & 0xff; hdr[35] = (imgsz >> 8) & 0xff;
    hdr[36] = (imgsz >> 16) & 0xff; hdr[37] = (imgsz >> 24) & 0xff;
    fwrite(hdr, 1, 54, f);

    for (y = h - 1; y >= 0; y--) {
        int x;
        uint8_t pad[4] = { 0 };
        for (x = 0; x < w; x++) {
            AuraColor c = pix[y * w + x];
            fputc(c.b, f);
            fputc(c.g, f);
            fputc(c.r, f);
        }
        fwrite(pad, 1, (size_t)(rowsz - w * 3), f);
    }
    fclose(f);
}

/* --- framebuffer output ------------------------------------------------- */

static int fb_open(int *w, int *h, AuraColor **map)
{
    int fd = open("/dev/fb0", O_RDWR);
    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;
    AuraColor *pix;
    size_t size;

    if (fd < 0)
        return -1;
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) != 0 ||
        ioctl(fd, FBIOGET_FSCREENINFO, &finfo) != 0) {
        close(fd);
        return -1;
    }
    if (vinfo.bits_per_pixel != 32) {
        /* other depths need conversion; the EFI simplefb is 32bpp */
        close(fd);
        return -1;
    }
    *w = (int)vinfo.xres;
    *h = (int)vinfo.yres;
    size = finfo.smem_len ? finfo.smem_len
                          : (size_t)(*w) * (*h) * sizeof(AuraColor);
    pix = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (pix == MAP_FAILED) {
        close(fd);
        return -1;
    }
    *map = pix;
    return fd;
}

int main(int argc, char **argv)
{
    if (argc >= 3 && !strcmp(argv[1], "--to-bmp")) {
        int w = 1920, h = 1080;
        AuraColor *pix = malloc((size_t)w * h * sizeof(AuraColor));
        if (!pix)
            return 1;
        render_frame(pix, w, h, 0);
        write_bmp(argv[2], pix, w, h);
        free(pix);
        return 0;
    }

    {
        int w, h, fd, progress = 0;
        AuraColor *pix;

        fd = fb_open(&w, &h, &pix);
        if (fd < 0)
            return 1;

        /* two frames: initial + progress update, then hold (initramfs
         * hands off to the compositor without ever clearing us) */
        render_frame(pix, w, h, progress);
        for (progress = 1; progress <= 100; progress += 20) {
            render_frame(pix, w, h, progress);
            usleep(40000);
        }
        munmap(pix, (size_t)w * h * sizeof(AuraColor));
        close(fd);
    }
    return 0;
}
