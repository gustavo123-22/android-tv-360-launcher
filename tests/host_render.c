/* Native regression test: compile and exercise the dashboard drawing and launch code. */
#define TVHOME360_HOST_TEST 1
#include "../main.c"
#include <assert.h>
#include <stdlib.h>

static bool tracing = false;
static int expected_blocks = -1;
static char captured_path[APP_PATH_BYTES];
static TVHome360LaunchData captured_handoff;
static int launch_calls = 0;
const char *const ExLoadedImageName = "game:\\TVHome360.xex";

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

int xsdk_launch(const char *path, const void *data, size_t size_bytes)
{
    assert(path != NULL);
    assert(size_bytes == sizeof captured_handoff);
    (void)snprintf(captured_path, sizeof captured_path, "%s", path);
    memcpy(&captured_handoff, data, sizeof captured_handoff);
    launch_calls++;
    errno = ENOENT; /* A host test cannot transfer control to an Xbox title. */
    return -1;
}

int main(void)
{
    const int widths[] = {1, 20, 13, 128, 2, 19, 1, 27};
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

    char config_line[] = "  NETFLIX = tests/host_render.c  \r\n";
    assert(parse_app_config_line(config_line));
    assert(strcmp(app_paths[0], "tests/host_render.c") == 0);
    char comment_line[] = "# sample comment\n";
    assert(!parse_app_config_line(comment_line));
    char unknown_line[] = "DISNEY=games\\Disney.xex\n";
    assert(!parse_app_config_line(unknown_line));

    app_paths[1][0] = '\0';
    activate_app(1);
    assert(strstr(status_line, "YouTube sem caminho") != NULL);
    assert(launch_calls == 0);

    activate_app(0);
    assert(launch_calls == 1);
    assert(strcmp(captured_path, "tests/host_render.c") == 0);
    assert(memcmp(captured_handoff.magic, TVHOME360_LAUNCH_MAGIC, sizeof captured_handoff.magic) == 0);
    assert(strcmp(captured_handoff.return_path, ExLoadedImageName) == 0);
    assert(strstr(status_line, "Falha ao iniciar Netflix") != NULL);

    (void)snprintf(status_line, sizeof status_line,
                   "D-PAD: navegar   A: iniciar app   B: voltar ao dashboard");
    expected_blocks = -1;
    tracing = true;
    draw_dashboard(SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0);
    fprintf(stderr, "PASS: repeated fills, all focus positions, 5 frames, config parsing, launch handoff and clipping\n");
    return 0;
}
