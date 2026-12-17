#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef TVHOME360_HOST_TEST
/* Host regression test supplies only the two drawing callbacks used below. */
void xsdk_text_draw(int32_t x, int32_t y, uint32_t scale, uint32_t argb, const char *utf8);
void xsdk_gpu_set_target(uint32_t width, uint32_t height);
#else
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/text.h"
#endif

#define SCREEN_WIDTH 1280
#define SCREEN_HEIGHT 720
#define CELL_WIDTH 10
#define CELL_HEIGHT 20
#define MAX_COLUMNS (SCREEN_WIDTH / CELL_WIDTH)
#define BLOCK_BYTES 3
#define CLEAR_ARGB 0xFF06191F
#define WHITE 0xFFF4F7FA
#define MUTED 0xFFAEBBC2
#define RED 0xFFE50914
#define BLUE 0xFF1688E8

static char status_line[128] = "D-PAD: navegar   A: selecionar   B: sair";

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

static const Tile app_tiles[] = {
    {29, 6, 19, 5}, {49, 7, 13, 4}, {63, 7, 13, 4},
    {77, 7, 13, 4}, {91, 7, 13, 4}, {105, 7, 13, 4}
};
static const Tile watch_tiles[] = {
    {29, 14, 20, 7}, {51, 14, 20, 7}, {73, 14, 20, 7}, {95, 14, 20, 7}
};
static const Tile recommended_tiles[] = {
    {29, 24, 20, 9}, {51, 24, 20, 9}, {73, 24, 20, 9}, {95, 24, 20, 9}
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

    /* Keep this exact-width line local: card widths vary, and a shared shortened string
       otherwise keeps an old NUL in it and collapses later fills to narrow stripes. */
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

static void draw_text(int column, int row, uint32_t color, const char *text)
{
    xsdk_text_draw(column * CELL_WIDTH, row * CELL_HEIGHT, 1, color, text);
}

static void fill_gradient(Tile tile, const uint32_t *colors, int color_count)
{
    for (int row = 0; row < tile.h; row++) {
        const int index = row * color_count / tile.h;
        fill_cells(tile.x, tile.y + row, tile.w, 1, colors[index]);
    }
}

static void draw_sidebar(void)
{
    /* Three simple, oversized lane icons echo the supplied TV-home reference. */
    xsdk_text_draw(90, 135, 3, RED, "●");
    xsdk_text_draw(100, 155, 2, WHITE, "▦");
    draw_text(8, 10, MUTED, "Apps");

    xsdk_text_draw(90, 295, 3, BLUE, "●");
    xsdk_text_draw(100, 315, 2, WHITE, "▶");
    draw_text(6, 18, MUTED, "Watch Next");

    xsdk_text_draw(90, 455, 3, 0xFFF8FAFC, "●");
    xsdk_text_draw(90, 475, 1, RED, "N");
    draw_text(6, 27, MUTED, "Recommended");
}

static void draw_header(void)
{
    xsdk_text_draw(115, 47, 2, RED, "●");
    draw_text(18, 3, MUTED, "Search movies, TV, and more");
    draw_text(92, 3, 0xFF70BDF4, "2");
    draw_text(98, 3, MUTED, "SETTINGS");
    draw_text(116, 3, MUTED, "2:55");
}

static void draw_app_tiles(void)
{
    for (int i = 0; i < 6; i++) {
        const Tile tile = app_tiles[i];
        fill_cells(tile.x, tile.y, tile.w, tile.h, app_colors[i]);
    }
    draw_text(32, 8, RED, "NETFLIX");
    draw_text(50, 8, WHITE, "YouTube");
    draw_text(66, 8, 0xFF232323, "NBC");
    draw_text(79, 8, WHITE, "ZATTOO");
    draw_text(95, 8, WHITE, "NBA");
    draw_text(106, 8, WHITE, "myCANAL");
}

static void draw_watch_cards(void)
{
    static const uint32_t gradients[4][4] = {
        {0xFF452431, 0xFF6D3440, 0xFF9A4D4A, 0xFF322536},
        {0xFF171D38, 0xFF252C52, 0xFF41466C, 0xFF202637},
        {0xFF144438, 0xFF17634F, 0xFF24866B, 0xFF18392F},
        {0xFF573B29, 0xFF8D5130, 0xFFBB7040, 0xFF50362C}
    };
    static const char *const titles[4][2] = {
        {"ACTION", "38 MIN LEFT"}, {"NIGHT RUN", "EPISODE 04"},
        {"THE JOURNEY", "12 MIN LEFT"}, {"MYSTERY", "EPISODE 02"}
    };
    for (int i = 0; i < 4; i++) {
        const Tile tile = watch_tiles[i];
        fill_gradient(tile, gradients[i], 4);
        xsdk_text_draw((tile.x + 2) * CELL_WIDTH, (tile.y + 1) * CELL_HEIGHT, 2,
            i == 2 ? 0xFFFFD17A : 0xFFDDE8F1, "●");
        draw_text(tile.x + 1, tile.y + tile.h - 3, WHITE, titles[i][0]);
        draw_text(tile.x + 1, tile.y + tile.h - 2, 0xFFD0D8DF, titles[i][1]);
    }
}

static void draw_recommended_cards(void)
{
    static const uint32_t gradients[4][5] = {
        {0xFF191D29, 0xFF262A38, 0xFF3B3440, 0xFF513444, 0xFF211F2A},
        {0xFFF1EEE8, 0xFFD9D7D2, 0xFFB9B8B4, 0xFF868A8C, 0xFF4D5156},
        {0xFFFFD697, 0xFFFFC76F, 0xFFE9A956, 0xFFCF8246, 0xFF89533C},
        {0xFF181722, 0xFF242335, 0xFF34334B, 0xFF4B3348, 0xFF211E2E}
    };
    static const char *const titles[4][2] = {
        {"HOUSE OF", "CARDS"}, {"MASTER", "OF NONE"},
        {"GIRLBOSS", "SEASON 1"}, {"STRANGER", "THINGS"}
    };
    for (int i = 0; i < 4; i++) {
        const Tile tile = recommended_tiles[i];
        fill_gradient(tile, gradients[i], 5);
        draw_text(tile.x + 1, tile.y + 1, RED, "NETFLIX");
        draw_text(tile.x + 1, tile.y + tile.h - 4, i == 1 ? 0xFF1D2529 : WHITE, titles[i][0]);
        draw_text(tile.x + 1, tile.y + tile.h - 3, i == 1 ? 0xFF1D2529 : WHITE, titles[i][1]);
    }
}

static Tile focused_tile(int row, int column)
{
    if (row == 0)
        return app_tiles[column];
    if (row == 1)
        return watch_tiles[column];
    return recommended_tiles[column];
}

static int focused_item_index(int row, int column)
{
    if (row == 0)
        return column;
    if (row == 1)
        return 6 + column;
    return 10 + column;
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
    draw_text(29, 12, MUTED, "WATCH NEXT");
    draw_watch_cards();
    draw_text(29, 22, MUTED, "RECOMMENDED FOR YOU");
    draw_recommended_cards();

    outline_cells(focused_tile(focus_row, focus_column), WHITE);
    draw_text(29, 34, 0xFF8FA0AA, status_line);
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
        (void)snprintf(status_line, sizeof status_line,
            "DEMO: %s selecionado - esta interface nao inicia streaming.", item_names[item]);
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
            /* Clear the GPU target before the first text pass; the first eDRAM contents are unspecified. */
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
    xsdk_log_write("TVHome360: Android TV-inspired home screen; D-pad navigates, A selects, B exits.");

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
