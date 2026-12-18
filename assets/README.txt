dashboard-preview.png is a 1280x720 software simulation of the current drawing calls in ../main.c, exercised by ../tests/host_render.c and rendered with the xsdk bitmap font src/text_font.h. It is not an Xbox GPU capture and cannot validate physical console output.

Regenerate from the repository root with:
  XSDK_ROOT=/path/to/xsdk python3 assets/render_preview.py

Requires Python 3, Pillow, a native C compiler (cc), and the xsdk source tree. The native checks also cover repeated fills, every focus position, app-config parsing, return handoff data, and clipping.
