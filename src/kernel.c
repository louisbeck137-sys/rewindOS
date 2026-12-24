#include <stdint.h>
#include <stddef.h>
#include "limine.h"

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[4] = {
    0xf6b8f4b39de7d1ae,
    0xfab91a6940fcb9cf,
    0x785c6ed015d3e316,
    0x181e920a7852b9d9
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile uint64_t limine_base_revision[3] = {
    0xf9562b2d5c95a6c8,
    0x6a7b384944536bdc,
    3
};

__attribute__((used, section(".limine_requests"), aligned(8)))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0,
    .response = NULL
};

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[2] = {
    0xadc0e0531bb10d03,
    0x9572709f31764c62
};

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_initialize(void)
{
    outb(0x3f9U, 0x00U);
    outb(0x3fbU, 0x80U);
    outb(0x3f8U, 0x03U);
    outb(0x3f9U, 0x00U);
    outb(0x3fbU, 0x03U);
    outb(0x3faU, 0xc7U);
    outb(0x3fcU, 0x0bU);
}

static void serial_write_char(char value)
{
    uint32_t timeout = 100000U;

    while ((inb(0x3fdU) & 0x20U) == 0U && timeout != 0U) {
        timeout--;
    }

    if (timeout != 0U) {
        outb(0x3f8U, (uint8_t)value);
    }
}

static void serial_write(const char *value)
{
    while (*value != '\0') {
        serial_write_char(*value);
        value++;
    }
}

static uint32_t rgb(uint8_t red, uint8_t green, uint8_t blue,
                    const struct limine_framebuffer *framebuffer)
{
    uint32_t pixel = 0U;

    pixel |= ((uint32_t)red >> (8U - framebuffer->red_mask_size))
             << framebuffer->red_mask_shift;
    pixel |= ((uint32_t)green >> (8U - framebuffer->green_mask_size))
             << framebuffer->green_mask_shift;
    pixel |= ((uint32_t)blue >> (8U - framebuffer->blue_mask_size))
             << framebuffer->blue_mask_shift;

    return pixel;
}

static void fill_rect(volatile uint32_t *pixels,
                      uint64_t pitch_pixels,
                      uint64_t screen_width,
                      uint64_t screen_height,
                      uint64_t x,
                      uint64_t y,
                      uint64_t width,
                      uint64_t height,
                      uint32_t color)
{
    uint64_t end_x = x + width;
    uint64_t end_y = y + height;

    if (x >= screen_width || y >= screen_height) {
        return;
    }

    if (end_x < x || end_x > screen_width) {
        end_x = screen_width;
    }

    if (end_y < y || end_y > screen_height) {
        end_y = screen_height;
    }

    for (uint64_t row = y; row < end_y; row++) {
        volatile uint32_t *line = pixels + (row * pitch_pixels);

        for (uint64_t column = x; column < end_x; column++) {
            line[column] = color;
        }
    }
}

static void draw_desktop(struct limine_framebuffer *framebuffer)
{
    volatile uint32_t *pixels;
    uint64_t width;
    uint64_t height;
    uint64_t pitch_pixels;
    uint64_t taskbar_height;
    uint64_t window_width;
    uint64_t window_height;
    uint64_t window_x;
    uint64_t window_y;
    uint32_t background;
    uint32_t panel;
    uint32_t panel_light;
    uint32_t accent;
    uint32_t white;
    uint32_t shadow;

    if (framebuffer == NULL || framebuffer->address == NULL ||
        framebuffer->bpp != 32U ||
        framebuffer->memory_model != LIMINE_FRAMEBUFFER_RGB) {
        serial_write("rewindOS: unsupported framebuffer format\r\n");
        return;
    }

    pixels = (volatile uint32_t *)framebuffer->address;
    width = framebuffer->width;
    height = framebuffer->height;
    pitch_pixels = framebuffer->pitch / sizeof(uint32_t);

    background = rgb(18U, 28U, 48U, framebuffer);
    panel = rgb(25U, 34U, 52U, framebuffer);
    panel_light = rgb(39U, 52U, 76U, framebuffer);
    accent = rgb(0U, 120U, 215U, framebuffer);
    white = rgb(235U, 241U, 250U, framebuffer);
    shadow = rgb(8U, 13U, 24U, framebuffer);

    fill_rect(pixels, pitch_pixels, width, height,
              0U, 0U, width, height, background);

    /* Simple geometric wallpaper. */
    fill_rect(pixels, pitch_pixels, width, height,
              width / 2U, 0U, width / 2U, height, rgb(22U, 43U, 72U, framebuffer));
    fill_rect(pixels, pitch_pixels, width, height,
              width / 8U, height / 8U, width / 3U, 3U, rgb(30U, 64U, 103U, framebuffer));
    fill_rect(pixels, pitch_pixels, width, height,
              width / 5U, height / 8U, 3U, height / 2U, rgb(30U, 64U, 103U, framebuffer));

    /* Centered first-run desktop panel. */
    window_width = width > 900U ? 720U : width * 3U / 4U;
    window_height = height > 650U ? 430U : height * 2U / 3U;
    window_x = (width - window_width) / 2U;
    window_y = (height - window_height) / 2U;

    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 8U, window_y + 8U,
              window_width, window_height, shadow);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x, window_y,
              window_width, window_height, panel);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x, window_y,
              window_width, 42U, panel_light);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 28U, window_y + 70U,
              56U, 56U, accent);

    /* Four-pane rewindOS mark. */
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 38U, window_y + 80U, 16U, 16U, white);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 58U, window_y + 80U, 16U, 16U, white);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 38U, window_y + 100U, 16U, 16U, white);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 58U, window_y + 100U, 16U, 16U, white);

    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 28U, window_y + 158U,
              window_width - 56U, 3U, panel_light);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 28U, window_y + 190U,
              window_width / 2U, 10U, panel_light);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 28U, window_y + 216U,
              window_width * 2U / 3U, 10U, panel_light);
    fill_rect(pixels, pitch_pixels, width, height,
              window_x + 28U, window_y + 242U,
              window_width / 3U, 10U, panel_light);

    fill_rect(pixels, pitch_pixels, width, height,
              window_x + window_width - 150U,
              window_y + window_height - 66U,
              122U, 38U, accent);

    /* Taskbar. */
    taskbar_height = height >= 600U ? 48U : 36U;
    fill_rect(pixels, pitch_pixels, width, height,
              0U, height - taskbar_height,
              width, taskbar_height, panel);
    fill_rect(pixels, pitch_pixels, width, height,
              12U, height - taskbar_height + 8U,
              32U, 32U, accent);

    fill_rect(pixels, pitch_pixels, width, height,
              20U, height - taskbar_height + 14U, 7U, 7U, white);
    fill_rect(pixels, pitch_pixels, width, height,
              29U, height - taskbar_height + 14U, 7U, 7U, white);
    fill_rect(pixels, pitch_pixels, width, height,
              20U, height - taskbar_height + 23U, 7U, 7U, white);
    fill_rect(pixels, pitch_pixels, width, height,
              29U, height - taskbar_height + 23U, 7U, 7U, white);

    fill_rect(pixels, pitch_pixels, width, height,
              58U, height - taskbar_height + 13U,
              140U, 22U, panel_light);
}

void kernel_main(void)
{
    struct limine_framebuffer_response *response;

    serial_initialize();
    serial_write("\r\nrewindOS 1.0 kernel booted\r\n");

    response = framebuffer_request.response;

    if (response == NULL || response->framebuffer_count == 0U ||
        response->framebuffers == NULL) {
        serial_write("rewindOS: no framebuffer returned by Limine\r\n");
        for (;;) {
            __asm__ volatile ("cli; hlt");
        }
    }

    draw_desktop(response->framebuffers[0]);
    serial_write("rewindOS: framebuffer desktop initialized\r\n");

    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}
