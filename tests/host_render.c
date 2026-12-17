/* Native regression test: compile and exercise the dashboard drawing code itself. */
#define TVHOME360_HOST_TEST 1
#include "../main.c"
#include <assert.h>
#include <stdlib.h>

static bool tracing = false;
static int expected_blocks = -1;

void xsdk_gpu_set_target(uint32_t width, uint32_t height)
{
    assert(width == SCREEN_WIDTH && height == SCREEN_HEIGHT);
}

void xsdk_text_draw(int32_t x, int32_t y, uint32_t scale, uint32_t argb, const char *utf8)
{
    int glyphs = 0;
    for (const unsigned char *p = (const unsigned char *)utf8; *p; p++)
        if ((*p & 0xC0) != 0x80) glyphs++;
    assert(x >= 0 && y >= 0 && scale >= 1 && scale <= 8);
    assert(x + glyphs * CELL_WIDTH * (int)scale <= SCREEN_WIDTH);
    assert(y + CELL_HEIGHT * (int)scale <= SCREEN_HEIGHT);
    if (expected_blocks >= 0) {
        assert(glyphs == expected_blocks);
        assert(strlen(utf8) == (size_t)expected_blocks * BLOCK_BYTES);
        for (int i = 0; i < expected_blocks; i++)
            assert(memcmp(utf8 + i * BLOCK_BYTES, "\xE2\x96\x88", BLOCK_BYTES) == 0);
    }
    if (tracing) printf("%d %d %u %08x\t%s\n", x, y, scale, argb, utf8);
}

int main(void)
{
    const int widths[] = {1, 20, 13, 128, 2, 19, 1, 20};
    /* Repeated short-then-wide fills reproduce the former cross-call NUL bug. */
    for (int frame = 0; frame < 5; frame++) {
        for (size_t i = 0; i < sizeof widths / sizeof widths[0]; i++) {
            expected_blocks = widths[i];
            fill_cells(0, 0, widths[i], 1, WHITE);
        }
        expected_blocks = -1;
        for (int row = 0; row < 3; row++)
            for (int col = 0; col < row_counts[row]; col++)
                draw_dashboard(SCREEN_WIDTH, SCREEN_HEIGHT, row, col);
    }
    expected_blocks = -1;
    tracing = true;
    draw_dashboard(SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0);
    fprintf(stderr, "PASS: repeated fills, every focus position, and 5 frames\n");
    return 0;
}
