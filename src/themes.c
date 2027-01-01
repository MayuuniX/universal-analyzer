#include "themes.h"

static const char *names[] = {
    "Midnight", "Solarized Dark", "Monokai", "Light", "High Contrast"
};

/* Shared progress bar styles to keep code clean */
#define PROGRESS_CSS \
"progressbar > trough { background: rgba(0,0,0,0.2); border-radius: 6px; min-height: 12px; }\n" \
"progressbar > trough > progress { border-radius: 6px; }\n"

static const char *css[] = {
/* 0 — Midnight */
"* { font-family: 'Noto Sans', 'DejaVu Sans', sans-serif; font-size: 13px; }\n"
"window { background: #0d1117; color: #c9d1d9; }\n"
"headerbar { background: #161b22; color: #c9d1d9; border-bottom: 1px solid #30363d; box-shadow: none; padding: 6px 10px; min-height: 24px; }\n"
"paned > separator { background: #30363d; min-width: 1px; min-height: 1px; }\n"
"button { background: #21262d; color: #c9d1d9; border: 1px solid #30363d; border-radius: 6px; padding: 6px 14px; min-height: 22px; transition: all 120ms; }\n"
"button:hover { background: #30363d; border-color: #58a6ff; color: #ffffff; }\n"
"button:active, button:checked { background: #1f6feb; border-color: #1f6feb; color: #ffffff; }\n"
"entry { background: #0d1117; color: #c9d1d9; border: 1px solid #30363d; border-radius: 6px; padding: 6px 10px; min-height: 20px; }\n"
"entry:focus { border-color: #58a6ff; box-shadow: 0 0 0 2px rgba(88,166,255,0.35); }\n"
"list, listbox { background: #161b22; color: #c9d1d9; border-radius: 6px; }\n"
"list row { padding: 8px 6px; border-radius: 6px; margin: 2px 4px; transition: all 150ms; border: 1px solid transparent; }\n"
"list row:hover { background: #21262d; border-color: #30363d; }\n"
"list row:selected { background: #1f6feb; color: #ffffff; }\n"
"list row:selected label { color: #ffffff; }\n"
"label { color: #c9d1d9; }\n"
"scrolledwindow { border: 1px solid #30363d; border-radius: 6px; }\n"
"separator { background: #30363d; }\n"
"textview text { background: #161b22; color: #c9d1d9; padding: 8px; }\n"
"dialog { background: #0d1117; }\n"
"switch { background: #30363d; border-radius: 12px; }\n"
"switch:checked { background: #238636; }\n"
"switch slider { background: #ffffff; border-radius: 10px; }\n"
"scrollbar slider { background: #30363d; border-radius: 4px; min-width: 8px; min-height: 8px; }\n"
"scrollbar slider:hover { background: #58a6ff; }\n"
PROGRESS_CSS
"progressbar > trough > progress { background: #58a6ff; }\n",

/* 1 — Solarized Dark */
"* { font-family: 'Noto Sans', 'DejaVu Sans', sans-serif; font-size: 13px; }\n"
"window { background: #002b36; color: #93a1a1; }\n"
"headerbar { background: #073642; color: #eee8d5; border-bottom: 1px solid #586e75; padding: 6px 10px; }\n"
"paned > separator { background: #586e75; }\n"
"button { background: #073642; color: #eee8d5; border: 1px solid #586e75; border-radius: 6px; padding: 6px 14px; transition: all 120ms; }\n"
"button:hover { background: #586e75; color: #fdf6e3; }\n"
"button:active, button:checked { background: #268bd2; border-color: #268bd2; color: #fdf6e3; }\n"
"entry { background: #002b36; color: #93a1a1; border: 1px solid #586e75; border-radius: 6px; padding: 6px 10px; }\n"
"entry:focus { border-color: #268bd2; box-shadow: 0 0 0 2px rgba(38,139,210,0.35); }\n"
"list row { padding: 8px 6px; border-radius: 6px; margin: 2px 4px; }\n"
"list row:hover { background: #0a4a57; }\n"
"list row:selected { background: #268bd2; color: #fdf6e3; }\n"
"list row:selected label { color: #fdf6e3; }\n"
"textview text { background: #002b36; color: #93a1a1; padding: 8px; }\n"
"switch:checked { background: #859900; }\n"
"scrollbar slider { background: #586e75; border-radius: 4px; }\n"
"scrollbar slider:hover { background: #268bd2; }\n"
PROGRESS_CSS
"progressbar > trough > progress { background: #268bd2; }\n",

/* 2 — Monokai */
"* { font-family: 'Noto Sans Mono', 'DejaVu Sans Mono', monospace; font-size: 13px; }\n"
"window { background: #272822; color: #f8f8f2; }\n"
"headerbar { background: #1e1f1c; color: #f8f8f2; border-bottom: 1px solid #49483e; padding: 6px 10px; }\n"
"button { background: #3e3d32; color: #f8f8f2; border: 1px solid #49483e; border-radius: 4px; padding: 6px 14px; }\n"
"button:hover { background: #49483e; border-color: #a6e22e; color: #f8f8f2; }\n"
"button:active, button:checked { background: #a6e22e; border-color: #a6e22e; color: #272822; }\n"
"entry { background: #1e1f1c; color: #f8f8f2; border: 1px solid #49483e; border-radius: 4px; padding: 6px 10px; }\n"
"entry:focus { border-color: #a6e22e; }\n"
"list row { padding: 8px 6px; border-radius: 6px; margin: 2px 4px; }\n"
"list row:hover { background: #3e3d32; }\n"
"list row:selected { background: #a6e22e; color: #272822; }\n"
"list row:selected label { color: #272822; }\n"
"textview text { background: #272822; color: #f8f8f2; padding: 8px; }\n"
"switch:checked { background: #a6e22e; }\n"
PROGRESS_CSS
"progressbar > trough > progress { background: #a6e22e; }\n",

/* 3 — Light */
"* { font-family: 'Noto Sans', 'DejaVu Sans', sans-serif; font-size: 13px; }\n"
"window { background: #ffffff; color: #1f2328; }\n"
"headerbar { background: #f6f8fa; color: #1f2328; border-bottom: 1px solid #d0d7de; padding: 6px 10px; }\n"
"button { background: #f6f8fa; color: #1f2328; border: 1px solid #d0d7de; border-radius: 6px; padding: 6px 14px; }\n"
"button:hover { background: #eaeef2; border-color: #0969da; color: #0969da; }\n"
"button:active, button:checked { background: #0969da; border-color: #0969da; color: #ffffff; }\n"
"entry { background: #ffffff; color: #1f2328; border: 1px solid #d0d7de; border-radius: 6px; padding: 6px 10px; }\n"
"entry:focus { border-color: #0969da; }\n"
"list row { padding: 8px 6px; border-radius: 6px; margin: 2px 4px; }\n"
"list row:hover { background: #f6f8fa; }\n"
"list row:selected { background: #ddf4ff; color: #0969da; }\n"
"list row:selected label { color: #0969da; }\n"
"textview text { background: #ffffff; color: #1f2328; padding: 8px; }\n"
"switch:checked { background: #1a7f37; }\n"
PROGRESS_CSS
"progressbar > trough > progress { background: #0969da; }\n",

/* 4 — High Contrast */
"* { font-family: 'Noto Sans', 'DejaVu Sans', sans-serif; font-size: 14px; font-weight: bold; }\n"
"window { background: #000000; color: #ffffff; }\n"
"headerbar { background: #000000; color: #ffff00; border-bottom: 2px solid #ffff00; padding: 8px 12px; }\n"
"button { background: #000000; color: #ffffff; border: 2px solid #ffffff; border-radius: 0; padding: 8px 16px; }\n"
"button:hover { background: #ffff00; color: #000000; border-color: #ffff00; }\n"
"button:active, button:checked { background: #ffff00; color: #000000; border-color: #ffff00; }\n"
"entry { background: #000000; color: #ffffff; border: 2px solid #ffffff; border-radius: 0; padding: 6px 10px; }\n"
"entry:focus { border-color: #ffff00; }\n"
"list row { padding: 8px 6px; }\n"
"list row:hover { background: #333333; }\n"
"list row:selected { background: #ffff00; color: #000000; }\n"
"list row:selected label { color: #000000; }\n"
"textview text { background: #000000; color: #ffffff; padding: 8px; }\n"
"switch:checked { background: #ffff00; }\n"
PROGRESS_CSS
"progressbar > trough { border: 2px solid #ffffff; }\n"
"progressbar > trough > progress { background: #ffff00; border-radius: 0; }\n"
};

int         themes_count(void)   { return 5; }
const char *themes_name(int idx) { return (idx>=0 && idx<5) ? names[idx] : "?"; }
const char *themes_css(int idx)  { return (idx>=0 && idx<5) ? css[idx]   : css[0]; }
