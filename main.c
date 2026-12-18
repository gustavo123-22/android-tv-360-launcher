#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef TVHOME360_HOST_TEST
/* Native tests supply drawing, launch, and current-title callbacks. */
void xsdk_text_draw(int32_t x, int32_t y, uint32_t scale, uint32_t argb, const char *utf8);
void xsdk_gpu_set_target(uint32_t width, uint32_t height);
int xsdk_launch(const char *path, const void *data, size_t size_bytes);
extern const char *const ExLoadedImageName;
#else
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/text.h"
#include "xsdk/xam.h"
#endif

#include "include/tvhome360_launch.h"

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define CELL_WIDTH 10
#define CELL_HEIGHT 20
#define MAX_COLUMNS (SCREEN_WIDTH / CELL_WIDTH)
#define BLOCK_BYTES 3
#define APP_COUNT 6
#define APP_PATH_BYTES 512
#define CLEAR_ARGB 0xFF06191F
#define WHITE 0xFFF4F7FA
#define MUTED 0xFFAEBBC2
#define RED 0xFFE50914
#define BLUE 0xFF1688E8

static char status_line[160] = "D-PAD: navegar   A: iniciar app   B: voltar ao dashboard";
static char app_paths[APP_COUNT][APP_PATH_BYTES];

static const char *const app_names[APP_COUNT] = {
    "Netflix", "YouTube", "NBC", "Zattoo", "NBA", "myCANAL"
};
static const char *const app_config_keys[APP_COUNT] = {
    "NETFLIX", "YOUTUBE", "NBC", "ZATTOO", "NBA", "MYCANAL"
};
static const char *const item_names[] = {
    "Netflix", "YouTube", "NBC", "Zattoo", "NBA", "myCANAL",
    "Aventura", "Noite na cidade", "Viagem", "Mistério",
    "House of Cards", "Master of None", "Girlboss", "Stranger Things"
};

typedef struct {
    int x;
    int y;
    int w;
    int h;
} Tile;

/* Pixel positions are expressed as 10 x 20 cells for the SDK text renderer. */
static const Tile app_tiles[] = {
    {29, 7, 19, 5}, {49, 8, 13, 4}, {63, 8, 13, 4},
    {77, 8, 13, 4}, {91, 8, 13, 4}, {105, 8, 13, 4}
};
static const Tile watch_tiles[] = {
    {29, 14, 27, 7}, {58, 14, 27, 7}, {87, 14, 27, 7}, {116, 14, 27, 7}
};
static const Tile recommended_tiles[] = {
    {29, 24, 27, 9}, {58, 24, 27, 9}, {87, 24, 27, 9}, {116, 24, 27, 9}
};
static const int row_counts[] = {6, 4, 4};

static const uint32_t app_colors[] = {
    0xFFF6F4F2, 0xFFE50914, 0xFFECEFF1, 0xFF22252B, 0xFF0878C9, 0xFF18232B
};

static void fill_cells(int x, int y, int columns, int rows, uint32_t color)
{
    if (columns <= 0 || rows <= 0 || x < 0 || y < 0)
        return;
    if (x >= MAX_COLUMNS || y >= SCREEN_HEIGHT / CELL_HEIGHT)
        return;
    if (columns > MAX_COLUMNS - x)
        columns = MAX_COLUMNS - x;
    if (rows > SCREEN_HEIGHT / CELL_HEIGHT - y)
        rows = SCREEN_HEIGHT / CELL_HEIGHT - y;

    /* A fresh exact-width UTF-8 block line prevents later fills from collapsing. */
    char line[MAX_COLUMNS * BLOCK_BYTES + 1];
    for (int i = 0; i < columns; i++) {
        line[i * BLOCK_BYTES + 0] = (char)0xE2;
        line[i * BLOCK_BYTES + 1] = (char)0x96;
        line[i * BLOCK_BYTES + 2] = (char)0x88;
    }
    line[columns * BLOCK_BYTES] = '\0';
    for (int row = 0; row < rows; row++)
        xsdk_text_draw(x * CELL_WIDTH, (y + row) * CELL_HEIGHT, 1, color, line);
}

static void outline_cells(Tile tile, uint32_t color)
{
    fill_cells(tile.x - 1, tile.y - 1, tile.w + 2, 1, color);
    fill_cells(tile.x - 1, tile.y + tile.h, tile.w + 2, 1, color);
    fill_cells(tile.x - 1, tile.y, 1, tile.h, color);
    fill_cells(tile.x + tile.w, tile.y, 1, tile.h, color);
}

/* The SDK font has fixed 10-pixel glyphs; clip ASCII labels at the 720p edge. */
static void draw_text_px(int x, int y, uint32_t scale, uint32_t color, const char *text)
{
    if (!text || x < 0 || y < 0 || scale == 0 || x >= SCREEN_WIDTH || y >= SCREEN_HEIGHT)
        return;
    const int max_glyphs = (SCREEN_WIDTH - x) / (CELL_WIDTH * (int)scale);
    const int max_rows = (SCREEN_HEIGHT - y) / (CELL_HEIGHT * (int)scale);
    if (max_glyphs <= 0 || max_rows <= 0)
        return;
    char clipped[160];
    size_t length = strlen(text);
    if (length > (size_t)max_glyphs)
        length = (size_t)max_glyphs;
    if (length >= sizeof clipped)
        length = sizeof clipped - 1;
    memcpy(clipped, text, length);
    clipped[length] = '\0';
    if (clipped[0])
        xsdk_text_draw(x, y, scale, color, clipped);
}

static void draw_text(int column, int row, uint32_t color, const char *text)
{
    draw_text_px(column * CELL_WIDTH, row * CELL_HEIGHT, 1, color, text);
}

static void fill_gradient(Tile tile, const uint32_t *colors, int color_count)
{
    for (int row = 0; row < tile.h; row++) {
        const int index = row * color_count / tile.h;
        fill_cells(tile.x, tile.y + row, tile.w, 1, colors[index]);
    }
}

static char *trim(char *text)
{
    while (*text == ' ' || *text == '\t' || *text == '\r' || *text == '\n')
        text++;
    size_t length = strlen(text);
    while (length > 0 && (text[length - 1] == ' ' || text[length - 1] == '\t' ||
                           text[length - 1] == '\r' || text[length - 1] == '\n'))
        text[--length] = '\0';
    return text;
}

/* Accepts one KEY=path line; keys are the six app names in apps.cfg. */
static bool parse_app_config_line(char *line)
{
    if (!line)
        return false;
    char *entry = trim(line);
    if (!*entry || *entry == '#' || *entry == ';')
        return false;
    char *equals = strchr(entry, '=');
    if (!equals)
        return false;
    *equals = '\0';
    char *key = trim(entry);
    char *path = trim(equals + 1);
    if (!*path)
        return false;
    for (int i = 0; i < APP_COUNT; i++) {
        if (strcmp(key, app_config_keys[i]) == 0) {
            (void)snprintf(app_paths[i], sizeof app_paths[i], "%s", path);
            return true;
        }
    }
    return false;
}

static void load_app_config(void)
{
    FILE *file = fopen("apps.cfg", "r");
    if (!file)
        return;
    char line[APP_PATH_BYTES + 64];
    while (fgets(line, sizeof line, file))
        (void)parse_app_config_line(line);
    fclose(file);
}

static void draw_sidebar(void)
{
    /* Large 60-pixel badges, drawn using safe fixed-width block fills. */
    fill_cells(10, 7, 4, 1, RED);
    fill_cells(9, 8, 6, 1, RED);
    fill_cells(10, 9, 4, 1, RED);
    xsdk_text_draw(110, 160, 1, WHITE, "▦");
    draw_text(8, 10, MUTED, "Apps");

    fill_cells(10, 15, 4, 1, BLUE);
    fill_cells(9, 16, 6, 1, BLUE);
    fill_cells(10, 17, 4, 1, BLUE);
    xsdk_text_draw(110, 320, 1, WHITE, "▶");
    draw_text(6, 18, MUTED, "Watch Next");

    fill_cells(10, 23, 4, 1, 0xFFF8FAFC);
    fill_cells(9, 24, 6, 1, 0xFFF8FAFC);
    fill_cells(10, 25, 4, 1, 0xFFF8FAFC);
    xsdk_text_draw(110, 480, 1, RED, "N");
    draw_text(6, 27, MUTED, "Recommended");
}

static void draw_header(void)
{
    xsdk_text_draw(135, 55, 2, RED, "●");
    draw_text(18, 3, MUTED, "Search movies, TV, and more");
    draw_text(91, 3, 0xFF70BDF4, "2");
    draw_text(97, 3, MUTED, "SETTINGS");
    draw_text(116, 3, MUTED, "2:55");
}

static void draw_app_tiles(void)
{
    for (int i = 0; i < APP_COUNT; i++) {
        const Tile tile = app_tiles[i];
        fill_cells(tile.x, tile.y, tile.w, tile.h, app_colors[i]);
    }
    draw_text_px(306, 177, 2, RED, "NETFLIX");
    draw_text_px(501, 181, 1, WHITE, "YouTube");
    draw_text_px(655, 181, 2, 0xFF232323, "NBC");
    draw_text_px(772, 181, 1, WHITE, "ZATTOO");
    draw_text_px(931, 181, 2, WHITE, "NBA");
    draw_text_px(1054, 181, 1, WHITE, "myCANAL");
}

static void draw_watch_cards(bool scroll_right)
{
    static const uint32_t gradients[4][5] = {
        {0xFF30233A, 0xFF67404F, 0xFF9C594E, 0xFFBA7150, 0xFF593644},
        {0xFF192342, 0xFF29375A, 0xFF4B5873, 0xFF344358, 0xFF202B45},
        {0xFF143F3A, 0xFF17614E, 0xFF26866A, 0xFF328B75, 0xFF1C4947},
        {0xFF382A34, 0xFF755039, 0xFFB9773F, 0xFFD49350, 0xFF61413A}
    };
    static const char *const titles[4][2] = {
        {"ACTION", "38 MIN LEFT"}, {"NIGHT RUN", "EPISODE 04"},
        {"THE JOURNEY", "12 MIN LEFT"}, {"MYSTERY", "EPISODE 02"}
    };
    for (int i = 0; i < 4; i++) {
        if (scroll_right && i == 0)
            continue;
        const Tile tile = watch_tiles[i - (scroll_right ? 1 : 0)];
        fill_gradient(tile, gradients[i], 5);
        fill_cells(tile.x + 3, tile.y + 1, 4, 2, 0xFFEAF0F4);
        xsdk_text_draw((tile.x + 4) * CELL_WIDTH, (tile.y + 1) * CELL_HEIGHT + 10,
                       1, 0xFF26343A, "▶");
        draw_text(tile.x + 1, tile.y + tile.h - 3, WHITE, titles[i][0]);
        draw_text(tile.x + 1, tile.y + tile.h - 2, 0xFFD0D8DF, titles[i][1]);
    }
}

static void draw_recommended_cards(bool scroll_right)
{
    static const uint32_t gradients[4][6] = {
        {0xFF191D29, 0xFF262A38, 0xFF3B3440, 0xFF513444, 0xFF46303D, 0xFF211F2A},
        {0xFFF1EEE8, 0xFFD9D7D2, 0xFFB9B8B4, 0xFF868A8C, 0xFF686C70, 0xFF4D5156},
        {0xFFFFD697, 0xFFFFC76F, 0xFFE9A956, 0xFFCF8246, 0xFFAA6846, 0xFF89533C},
        {0xFF181722, 0xFF242335, 0xFF34334B, 0xFF4B3348, 0xFF372B42, 0xFF211E2E}
    };
    static const char *const titles[4][2] = {
        {"HOUSE OF", "CARDS"}, {"MASTER", "OF NONE"},
        {"GIRLBOSS", "SEASON 1"}, {"STRANGER", "THINGS"}
    };
    for (int i = 0; i < 4; i++) {
        if (scroll_right && i == 0)
            continue;
        Tile tile = recommended_tiles[i - (scroll_right ? 1 : 0)];
        tile.y--;
        fill_gradient(tile, gradients[i], 6);
        draw_text(tile.x + 1, tile.y + 1, RED, "NETFLIX");
        draw_text_px((tile.x + 1) * CELL_WIDTH, (tile.y + tile.h - 4) * CELL_HEIGHT, 2,
                     i == 1 ? 0xFF1D2529 : WHITE, titles[i][0]);
        draw_text_px((tile.x + 1) * CELL_WIDTH, (tile.y + tile.h - 2) * CELL_HEIGHT, 2,
                     i == 1 ? 0xFF1D2529 : WHITE, titles[i][1]);
    }
}

static Tile focused_tile(int row, int column)
{
    if (row == 0)
        return app_tiles[column];
    if (row == 1)
        return watch_tiles[column == 3 ? 2 : column];
    Tile tile = recommended_tiles[column == 3 ? 2 : column];
    tile.y--;
    return tile;
}

static int focused_item_index(int row, int column)
{
    if (row == 0)
        return column;
    if (row == 1)
        return APP_COUNT + column;
    return APP_COUNT + 4 + column;
}

static void draw_dashboard(int width, int height, int focus_row, int focus_column)
{
    xsdk_gpu_set_target((uint32_t)width, (uint32_t)height);
    if (width != SCREEN_WIDTH || height != SCREEN_HEIGHT) {
        draw_text(4, 5, WHITE, "TV HOME 360 - configure a saida de video do Xbox para 720p.");
        draw_text(4, 7, MUTED, "O modo de apresentacao esperado e 1280 x 720.");
        return;
    }

    draw_header();
    draw_sidebar();
    draw_app_tiles();
    draw_text(29, 13, MUTED, "WATCH NEXT");
    draw_watch_cards(focus_row == 1 && focus_column == 3);
    draw_text(29, 22, MUTED, "RECOMMENDED FOR YOU");
    draw_recommended_cards(focus_row == 2 && focus_column == 3);

    outline_cells(focused_tile(focus_row, focus_column), WHITE);
    draw_text(29, 34, 0xFF8FA0AA, status_line);
}

static void activate_app(int index)
{
    if (index < 0 || index >= APP_COUNT)
        return;
    if (!app_paths[index][0]) {
        (void)snprintf(status_line, sizeof status_line,
                       "%s sem caminho: edite apps.cfg ao lado do XEX.", app_names[index]);
        return;
    }

    struct stat file_info;
    if (stat(app_paths[index], &file_info) != 0) {
        (void)snprintf(status_line, sizeof status_line,
                       "XEX nao encontrado para %s: confira apps.cfg.", app_names[index]);
        return;
    }

    TVHome360LaunchData handoff;
    memset(&handoff, 0, sizeof handoff);
    memcpy(handoff.magic, TVHOME360_LAUNCH_MAGIC, sizeof handoff.magic);
    if (ExLoadedImageName)
        (void)snprintf(handoff.return_path, sizeof handoff.return_path, "%s", ExLoadedImageName);

    errno = 0;
    (void)xsdk_launch(app_paths[index], &handoff, sizeof handoff);
    const int launch_error = errno;
    (void)snprintf(status_line, sizeof status_line,
                   "Falha ao iniciar %s (erro %d); verifique o caminho e o formato XEX.",
                   app_names[index], launch_error);
}

#ifndef TVHOME360_HOST_TEST
static bool handle_input(uint16_t pressed, int *focus_row, int *focus_column)
{
    if (pressed & (INPUT_GAMEPAD_BACK | INPUT_GAMEPAD_B))
        return false;

    if (pressed & INPUT_GAMEPAD_DPAD_LEFT) {
        *focus_column = (*focus_column + row_counts[*focus_row] - 1) % row_counts[*focus_row];
        status_line[0] = '\0';
    } else if (pressed & INPUT_GAMEPAD_DPAD_RIGHT) {
        *focus_column = (*focus_column + 1) % row_counts[*focus_row];
        status_line[0] = '\0';
    } else if (pressed & INPUT_GAMEPAD_DPAD_UP) {
        if (*focus_row > 0)
            (*focus_row)--;
        if (*focus_column >= row_counts[*focus_row])
            *focus_column = row_counts[*focus_row] - 1;
        status_line[0] = '\0';
    } else if (pressed & INPUT_GAMEPAD_DPAD_DOWN) {
        if (*focus_row < 2)
            (*focus_row)++;
        if (*focus_column >= row_counts[*focus_row])
            *focus_column = row_counts[*focus_row] - 1;
        status_line[0] = '\0';
    }

    if (pressed & INPUT_GAMEPAD_A) {
        const int item = focused_item_index(*focus_row, *focus_column);
        if (*focus_row == 0)
            activate_app(*focus_column);
        else
            (void)snprintf(status_line, sizeof status_line,
                           "%s: cartao ilustrativo; selecione um app acima para iniciar.", item_names[item]);
    }
    return true;
}

static void run_dashboard(int width, int height)
{
    int focus_row = 0;
    int focus_column = 0;
    uint16_t previous_buttons = 0;
    bool first_frame = true;
    bool running = true;

    while (running) {
        INPUT_STATE input = {0};
        uint16_t buttons = 0;
        if (XamInputGetState(0, 0, &input) == ERROR_SUCCESS)
            buttons = input.gamepad.buttons;
        const uint16_t pressed = (uint16_t)(buttons & (uint16_t)~previous_buttons);
        previous_buttons = buttons;
        running = handle_input(pressed, &focus_row, &focus_column);
        if (!running)
            break;

        uint32_t address = 0;
        NTSTATUS status = xsdk_present_begin(&address, 5000);
        if (!NT_SUCCESS(status)) {
            xsdk_log_write("TVHome360: xsdk_present_begin failed: 0x%08X", (unsigned)status);
            break;
        }

        if (first_frame) {
            xsdk_gpu_set_target((uint32_t)width, (uint32_t)height);
            xsdk_gpu_resolve(address, (uint32_t)width, (uint32_t)height, CLEAR_ARGB);
            first_frame = false;
        } else {
            draw_dashboard(width, height, focus_row, focus_column);
            xsdk_gpu_resolve(address, (uint32_t)width, (uint32_t)height, CLEAR_ARGB);
        }
        xsdk_present_end();
    }
}

int main(void)
{
    xsdk_log_write("TVHome360: 720p home launcher; D-pad navigates, A launches configured XEX.");
    load_app_config();

    NTSTATUS status = xsdk_gpu_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("TVHome360: xsdk_gpu_open failed: 0x%08X", (unsigned)status);
        return 1;
    }

    bool text_ready = false;
    bool present_ready = false;
    int exit_status = 0;
    uint32_t width = 0;
    uint32_t height = 0;

    status = xsdk_text_open();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("TVHome360: xsdk_text_open failed: 0x%08X", (unsigned)status);
        exit_status = 1;
        goto cleanup;
    }
    text_ready = true;

    status = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &width, &height);
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("TVHome360: xsdk_present_open failed: 0x%08X", (unsigned)status);
        exit_status = 1;
        goto cleanup;
    }
    present_ready = true;
    xsdk_log_write("TVHome360: display mode %ux%u", (unsigned)width, (unsigned)height);

    run_dashboard((int)width, (int)height);

cleanup:
    if (present_ready)
        xsdk_present_close();
    if (text_ready)
        xsdk_text_close();
    status = xsdk_gpu_close();
    if (!NT_SUCCESS(status)) {
        xsdk_log_write("TVHome360: xsdk_gpu_close failed: 0x%08X", (unsigned)status);
        exit_status = 1;
    }
    xsdk_log_write("TVHome360: returned to dashboard");
    return exit_status;
}
#endif
