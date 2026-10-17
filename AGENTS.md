# AGENTS.md - foo_bettertabs

## Build, test, package

- Build: `cmd //c build.bat Release x64` and `cmd //c build.bat Release Win32`. Read
  `build.log` / `build-Win32.log`. The build fails on post-Windows 7 imports on purpose.
- Tests: `cd test && cmd //c build_tests.bat` (see Tests). Results in `test/tests.out`; every
  EXIT code must be 0.
- Format: the sources follow `.clang-format`. Run `clang-format -i` on what you changed before
  committing; `clang-format --dry-run -Werror $(git ls-files "src/*.cpp" "src/*.h" "test/*.cpp")`
  must print nothing.
- Package: `cmd //c package.bat` -> `dist/foo_bettertabs.fb2k-component` (x86 at the root, x64
  in `x64/`, the help page at the root: an x64 install extracts the root too) and
  `dist/symbols/*.pdb`. Version in `src/version.h`.
- Cover colour and contrast come from `../fb2k-common` (shared with Enhanced Playlist Tabs, Media
  Bar and foo_onscreendisplay); change them there.
- Enhanced Playlist Tabs shares the strip, settings, Configure dialog and hosts (`TabsCore` here,
  `SwitcherCore` there; index-based here, keyed there). Codec field ids differ; each keeps its
  own. A fix in the shared parts usually belongs in both.

## Things to know

### Showing a tab's panel

Show and hide panel windows with `ShowWindow`, never `SWP_SHOWWINDOW`: Columns UI splitters show
their children only from `WM_SHOWWINDOW`, so a splitter tab would stay empty (`TabsCore::activate`;
`test/showwindow_test.cpp`). The strip and hot zone may keep using SWP flags.

After the show, `invalidate_shown_panel` (`src/platform/repaint.h`) invalidates the panel and every
visible `WS_CLIPCHILDREN` window in it. A host window covered by its own child gets no `WM_PAINT`
from `ShowWindow`, and some panels (foo_vis_avs) start rendering only from that paint. Don't use
`RDW_INTERNALPAINT`: foobar2000's main loop peeks with `PM_NOREMOVE`, which drops a paint that has
no update region. The container repaints the same way when it is shown itself
(`WM_WINDOWPOSCHANGED` with `SWP_SHOWWINDOW`, the DUI visibility notification). That repaint is
posted, because a CUI splitter shows its children before it is visible itself. Test:
`test/paint_test.cpp`.

A new panel's window is not always where the host asked for it: OpenLyrics' Columns UI panel
ignores the position and starts with no size. `ensure_window` reads the window's rectangle
(`window_rect_in`, `src/platform/window_rect.h`) instead of assuming the content rectangle, so the
switch that shows the panel sizes it. Test: `test/position_test.cpp`.

### Size limits

`TabsCore::compute_limits`: min = largest min, max = **largest** max of the created tabs (unlike
Columns UI's Tab stack). A page whose max is smaller than the container sits at its max size at
the top left (`TabsCore::child_rect`). Uncreated tabs do not count.

### The strip window

- A host may destroy the container's window and create a new one for the same object.
  `StripWindow::on_destroyed` (`WM_NCDESTROY`) resets everything that belonged to the old window:
  timers, mouse tracking, hover, press and drag, fades, the layered style and alpha, the cached
  backdrop. New per-window state gets reset there too.
- A failed paint fills the background and retries at most twice, then waits for the next resize
  or update; the first failure is logged (`on_strip_paint_failed`). Never invalidate on every
  failure (it starves `WM_TIMER`).
- `sync_size()` re-reads `GetClientRect` in `WM_SIZE` and `WM_PAINT`: with nested moves, the size
  in `WM_SIZE` can already be stale.
- The first `BindDC` costs about 20 ms (cold Direct2D init, once per process). The switch log
  shows it in the worst-paint breakdown; it is not a switch cost.

### Auto-hide windows must stay the topmost children

The hot zone and overlay strip must stay above every panel window. `SetParent` back into the
container and a panel's own `SetWindowPos(HWND_TOP)` bury them with no message and no
`EVENT_OBJECT_REORDER`. `TabsCore` watches `EVENT_OBJECT_PARENTCHANGE` (one out-of-context hook
per process, only while a hot zone exists, `ah_sync_parent_watch`) and re-raises in
`WM_SETCURSOR` as a fallback. `test/zorder_test.cpp` needs `test/compat.manifest` (layered
children need Windows 8+).

### Divider colour in Columns UI

`TabsCore::fill_background` paints `HostColours::layout` for a child's DC (the gaps between
transparent splitter panels) and the panel background only for our own DC. The value copies
Columns UI's layout background (RGB(51, 51, 51) dark, `COLOR_BTNFACE` light; `host_colours`);
update it if Columns UI changes. The divider width is Columns UI's own setting: don't add a second
one. Default UI leaves `layout` unset (falls back to the panel background).

### Keyboard focus

- `CtrlTabFilter` (a `message_filter`) hands Ctrl+Tab to the innermost container around the
  focus window that can switch; Enhanced Playlist Tabs does the same for its elements.
- A switch takes the focus along when it was in the old panel (or on the container window):
  `focus_panel` gives it to the panel or its first tab stop (`focus_target`), else to the strip,
  and never to a hidden auto-hide strip (it would pin itself shown).
- A plain click on the strip (`on_strip_click`: a tab or empty space, after the switch; a press
  on a selected tab on its release) brings the focus in from outside the container. Under
  auto-hide a panel without a tab stop takes it itself, not the strip. Focus already inside stays
  where it is: a nested container keeps Ctrl+Tab until the outer one switches tabs.

### Selection and block drag

- Strip items have no keys: the selection is a flag per item and the Shift anchor is an index.
  `set_items` with a different tab count clears the selection (the indices under it moved), and
  any change of the active tab resets the anchor to it. Ctrl/Shift+click takes the focus and
  `clear_selection` gives it back; `WM_KILLFOCUS` ends the selection; the active tab in the
  selection is outlined regardless of `UISF_HIDEFOCUS`. Enhanced Playlist Tabs has the same
  design; `test/render_test.cpp` `selection_test` covers it.
- `set_items` with the same count keeps the selection by index, so after a reorder the host must
  rebuild the strip in the new order (`TabsCore::on_strip_reorder_block` does) and the selection
  follows the moved tabs.
- A drag of a selected tab moves the whole selection; each item remembers `Item::drag_origin` so Esc
  can restore the order. The end reports `on_strip_reorder_block(moved, neighbour, before)` with
  original indices. Drags stay inside the visible window (`StripLayout::group_of`).
- Esc during a drag is caught by a short timer polling `GetAsyncKeyState` (the strip has no focus
  while capturing); the timer runs only while dragging.

### Pinned tabs

- `TabExtra::pin`: 0 none, 1 the start (left or top), 2 the end. `tabs_` is always in pin groups
  (start pins, unpinned, end pins): `group_pinned_tabs` puts them back after a load, an insert, a
  replace and a host's reorder. Columns UI's Layout page swaps two neighbours with two
  `replace_panel` calls, and each regroups, so a panel can't leave its group there.
- Pinning changes the pins and sorts by group (`grouped_order` in `src/model/tab_order.h`, a
  stable sort). The tabs were grouped, so that moves each changed tab no further than the edge of
  its new group nearest to where it was. The tab menu and the Configure dialog's Pin drop-down do
  the same.
- Moves stay in the group: the tab menu, strip drags (`StripLayout::group_of`) and Move up/down
  in the dialog. The strip keeps pinned tabs in view when the others overflow
  (`StripLayoutInput::pinned_start`/`pinned_end`).
- A pinned tab without an icon gets `StripWindow::pin_glyph()` unless `Settings::pin_icon` is off
  (Look page, Appearance menu). The pin is part of the strip items, so changing it calls
  `rebuild_strip`.
- The Pin drop-down needs a live container, like Move up and Remove: pinning reorders the tabs,
  which the dialog from Columns UI's Layout page (no window yet) can't do.

### Show only if

- `TabExtra::show_if`, compiled once per text into `Tab::show_if_script` (`update_condition`).
  `Tab::condition_hidden` is the last result and part of `tab_visible`; `extra.hidden` stays the
  hide by hand, so Show hidden tab lists only tabs hidden by hand that their condition allows.
- `on_playback` re-runs the conditions on every event it gets: a track opened, stopped, paused,
  its tags edited, dynamic info. Not as playback starts (`on_playback_starting`): the track is not
  open yet, so every track condition would be blank for a moment and its tab's neighbour would
  flash up before the new track brings the tab back. No playback time events, so nothing runs
  while a track plays.
- When the shown tab goes, its neighbour is shown (`fallback_after_removal`, as for a hide by
  hand). With none left the container is empty and `saved_active_` keeps that tab, which
  `ensure_active_valid` shows again when it comes back. The last-tab rule is only for hiding by
  hand. `activate()` ignores a tab that is not shown while the shown one still is, so the
  container never goes blank.

### Following playback

- `TabExtra::switch_on` (never, playback starts, every track), `switch_on_stop` and `switch_if`
  (Only if, compiled once per text into `Tab::switch_if_script`). Field 11 replaced field 7, the
  old when-playback-starts flag: it is still written (as `switch_on != never`) for older builds,
  and read only when 11 is missing or holds a value from a newer build.
- `PlaybackWatch` posts `started` for the first track of playback the user started (play, next,
  previous, a double click: `on_playback_starting` with any command but resume), at
  `on_playback_new_track`, so the title formatting has the track. Every other track is
  `new_track`: the next one of a playlist, the session resumed at startup. Stopping to start
  another track (`stop_reason_starting_another`) is no stop. `PlaybackWatch` keeps the playing
  track in `track_` (seeded from `get_now_playing` when it is created) and posts it with
  `stopped`.
- The rules are pure (`switch_rules.h`, `switch_test`): shown tabs whose `switch_on` (or
  `switch_on_stop`) fits the event take part, minus those whose Only if gives no text. Only if
  runs for the new track, or as playback stops for the track that stopped. Rank 1 with a set
  Show only if or Only if, else 0; the best rank wins, the active tab if it is among them, else
  the first. Several tabs may share an event.
- `on_playback` picks the target after the conditions ran and before the active tab's neighbour
  would take over: when a track hides the shown tab and switches to another, only that one is
  created (lazy children).

### Title formatting without a track

Never `titleformat_object::run(nullptr, ...)`: it crashes. `format_playing` (titles, Show only if,
Only if) runs for the playing track, `format_track` (Only if as playback stops) for the track that
stopped. Without a track both call `format_no_track`: `run_hook` with an empty location and an
empty `file_info`, behind `NoTrackHook`. Fields are empty and `$meta()`, `$info()` and the like
give nothing (without the `file_info` they print `[UNKNOWN FUNCTION]`); a blank title falls back
to the panel's name.

### The help page

- `docs/foo_bettertabs.html` is the help page: one self-contained file (styles and the script
  that marks the section being read in the contents are inline, nothing is loaded from outside,
  light and dark follow `prefers-color-scheme`), edited by hand and installed next to the DLL.
  Every example in it was run in foobar2000; check a new one the same way before adding it.
- Help in Configure and F1 (`WM_HELP`) open it at the section for the page shown
  (`help_link::page_sections`, in `page_ids` order); Help beside a title (Tabs page, Rename) and
  F1 in Rename open `help_link::title_formatting_section`. Those ids must stay in the page:
  `help_test` checks them.
- `open_help` gives the default browser a file URL with the `#section`: the http open command
  (`AssocQueryStringW`, `ASSOCF_IS_PROTOCOL` with the Windows 7 fallback) through
  `CreateProcessW`. Opening the file with `ShellExecuteW`, the fallback, drops the section. A
  missing file gets foobar2000's message box (`popup_message_v3`, dark in dark mode).

### Configure dialog

- Modeless when the container has a window (strip menu, Default UI edit menu):
  `run_configure(parent, true)` -> `open_configure_dialog`, so the strip can be hovered and used
  while it is open. It owns its state copy, is always live, registers with
  `modeless_dialog_manager` and deletes itself; OK / Cancel (or its owner closing) reach
  `TabsCore::configure_closed`, which applies the result or `configure_original_` (tabs removed
  on the Tabs page are destroyed only on OK). `configure_wnd_` pins an auto-hidden strip, makes a
  second Configure focus the open dialog, turns off drag reorder (`strip_settings`) and greys the
  menu items that change tabs or settings behind it (hide, rename, move, show hidden tab,
  Appearance, the edit-mode items); middle-click does nothing. `on_destroy` closes the dialog
  quietly (`close_configure_dialog`, no callback). Columns UI's Layout page stays modal
  (`show_config_popup`, it reads `get_config` after).
- The dialog's tab ids are indices into `config_tabs_`. A tab the layout removes while it is open
  leaves a null there (`forget_config_tab`, never an erase), and `preview` skips it.
- Pages: `page_ids` / `page_names` in `configure_dialog.cpp` (Strip, Look, Hover, Colours, Fonts,
  Tabs, Animation, Panels, Input, Visibility) and their help sections in `help_link.h`.
  `resource.h` has one block per page in that order (`IDD_PAGE_*` 110-119; control ids 1000 for
  the dialog, 1100, 1200, ... per page, 2100 for Rename). Ids are unique across all pages:
  `control(id)` finds a control on any of them.
- Layout: the style profile at the top of `foo_bettertabs.rc` (grid, rhythm, label style,
  Automatic boxes, colour pairs, buttons). Read it and the page around a new setting first.
- Change a label's text or enabled state only through `set_label` / `enable` (`repaint_behind`);
  plain `SetWindowText` / `EnableWindow` piles text up in dark mode.
- Tooltips: the `tips` table (control id, text); `create_tips` adds each to its control, to the
  label before it (a static ending in a colon) and as an area of the page, because a disabled
  control gets no mouse messages. A setting that is not obvious gets a row: what it does, its
  range, what 0 or Automatic means.
- Automatic values: a tooltip states the value, and ticking an Automatic box puts its slider or
  edit back on it (`on_command`). Both come from the constants in `settings.h` (`auto_fill_*`,
  `auto_chip_*`, `auto_hover_*`) and `auto_line_width` (2 px: an underline is 2 DIPs, an outline
  1.5 DIPs rounded); keep them in step. The Look page's sliders rest on the dark or light value
  (`ConfigureState::dark`).
- Combo boxes list their items in the enum's order unless a `*_items` table maps them
  (`item_index`, `pick_item`); "Custom colour" is always the last item.
- The strip menu's Appearance submenu is quick access to the main look settings, in the dialog's
  words (Rotate titles on side strips, Show every tab as a chip, Show a pin on pinned tabs, Fill
  strength under Active tab). A new item there uses the dialog's label.
- The Fonts page's Default shows the host size read back from whole pixels with
  `tenths_from_pixels` (`src/model/font_size.h`): 11 px at 96 DPI is 8 pt, not 8.3. A Columns UI
  size (DIPs) goes through `tenths_from_dips`: Columns UI makes its system fonts, and fonts kept
  from older settings, from GDI pixels, so a size of whole pixels at 96 DPI or at the system DPI
  reads back the same way (11 DIPs is 8 pt); other sizes convert as they are.

### Hover styles (Hover page)

- `Settings::hover_*` style the tabs other than the active one, `active_hover_*` the active tab
  (`StripWindow::hover_mark(active)`; shared with Enhanced Playlist Tabs). `HoverStyle::plain`
  (active only, the default) is the faint wash folded into the tab's own fill. `draw_tab` draws
  the mark (fill, outline via `fill_shape`, or underline) over the tab's own fill; an outlined
  tab's faint fill also shows the pointer.
- The page shows both sets side by side ("Other tabs" | "Active tab"): one control set each
  (`HoverSet` in `hover_sets`: `HoverFields` + `HoverIds`, `IDC_HOVER_*` and
  `IDC_HOVER_ACTIVE_*`); `hover_to_controls` / `hover_from_controls` / `hover_values` /
  `hover_enabled` run per set. The fade is shared by both sets and sits on the Animation page.
- The title of a hovered tab: `hover_text` / `active_hover_text` (`HoverText`: brighten,
  unchanged, the hover colour, a custom colour in `*_hover_text_argb`). Brighten is "to the full
  text colour" for the others and "lighter in OKLab, towards white" for the active tab. The codec
  still writes the older bool `s_active_hover_lighten` (brighten = 1) before
  `s_active_hover_text`, which wins.
- The fade keeps a `hover_level` per `Item` (so it moves with reorders) and is read only while
  `hover_fading_`; otherwise `index == hover_` decides. Anything that resets `hover_` on an item
  change must call `stop_hover_fade()`.

### Colours and fills

- The strip background is exactly the host background (no dark-mode lift).
- Text colours (Colours page): `custom_text` / `text_argb` for the other tabs (else the theme's
  text dimmed), `custom_active_text` / `active_text_argb` for the active tab and, when set, the
  selected tabs. Picked colours (these and the custom hover title) skip the strong-fill contrast
  rescue in `draw_tab` (`chosen`): the user asked for that colour.
- Automatic fill strength (`accent_strength` 0) for a pill or tab is `auto_fill_dark` /
  `auto_fill_light` (50 and 40 %). Both are at or above `strong_fill`, so the active title is
  checked for contrast against the fill.
- Chips (Look page): `chip_colour` (`ChipColour`: neutral ("Text colour") = the strip's text
  colour, a grey wash, accent = whatever the accent source gives, the cover's colour too, custom =
  `chip_argb`) and `chip_strength` (0 = `auto_chip_dark` / `auto_chip_light`, 18 and 15 %; else
  2-100). The active chip (underline, text only) adds half its strength, at least half the hover
  wash, so it shows at any strength. `StripWindow::chip_fill` / `chip_fill_alpha`; from
  `strong_fill` on the title is checked for contrast against the chip unless it is a picked colour.
- Tab / outlined-tab indicators share `tab_shape()` with Enhanced Playlist Tabs; keep them in sync.

### Transparent background (Colours page)

- The strip caches the parent's background (`DrawThemeParentBackground`) and refetches it on
  erase, move, size, theme-background changes and on any `WM_PAINT` whose rectangle is not inside
  what the strip invalidated itself (`StripWindow::invalidate` keeps `own_dirty_`; never call
  `InvalidateRect(wnd_, ...)` directly in the strip). So a host that repaints its background and
  invalidates its children without `RDW_ERASE` is picked up; a host that never invalidates them
  can't be. `TabsCore`'s erase handler forwards it to the host. Not for the layered auto-hide
  strip.
- `transparent_opacity` (0 = fully transparent): the strip's background at that alpha over the
  backdrop, one `FillRectangle` of the dirty rect in `render`.

## Performance

- A panel's window is created the first time its tab is shown (can be turned off). Inactive tabs are
  hidden and report themselves as not visible, so well-behaved panels do no work.
- A switch moves the new panel only if its rectangle went stale, shows it and hides the old one.
  Nothing else is moved or repainted.
- No timers or polling while idle. Auto-hide is event driven (`TrackMouseEvent`, the parent watch);
  a timer runs only while a delay is due, an animation plays, or a tab drag is in progress (to
  catch Esc).
- Only the strip is painted: double-buffered, dirty rectangles only, and no heap allocations in
  `WM_PAINT` (checked by the render test). Layout is linear in the tab count (shortening titles is
  a binary search of such passes).
- Measured on a 150 ms switch animation: about 11 strip paints, the slowest about 1 ms, no
  allocations. The first container's own setup takes about 18 ms.
- The DLL does not import Columns UI, so it loads where only the Default UI is installed.

## Tests

`test\build_tests.bat` builds and runs these tests:

- `codec_test`: settings and tabs survive a round trip, fields from newer versions are kept, and
  damaged data falls back to defaults.
- `order_test`: pin groups (`src/model/tab_order.h`): where pinning and unpinning move a tab.
- `switch_test`: the rules in `src/model/switch_rules.h`: what counts as no text, which tabs take
  part in a switch and which one wins.
- `layout_test`: tab positions for each width mode and alignment, overflow, and pinned tabs that
  stay in view.
- `render_test`: renders the strip offline, times it, counts allocations in the paint path and
  writes PNGs to `test\out\`. Also checks multi-select and block drag (reorder report, Esc cancel,
  clearing the selection), pinned tabs that stay in view with their pin, each hover style by
  pixels (`hover_test`, `test/out/hover_96.png`) and the transparent background (`transparent_test`:
  reuse, the refetch without an erase from real `WM_PAINT`s with the parent shown layered at
  alpha 1, the opacity, the text colours).
- `showwindow_test`, `zorder_test`: the window messages the tab switching relies on.
- `paint_test`: a panel shown by a tab switch gets `WM_PAINT` in a host window that its child
  covers, in a message loop that peeks like foobar2000's.
- `position_test`: a new panel that ignored the position it was created at is sized by the switch
  that shows it; one that took it is not moved again (also in a mirrored window).
- `help_test`: file URLs and browser command lines (`src/model/help_link.h`), and that
  `docs/foo_bettertabs.html` has every section the dialogs open.

Notes for the render test: pump only `WM_TIMER` for the strip (the real pointer is elsewhere, and
a posted `WM_MOUSELEAVE` ends the hover); a test that needs the title as drawn sets
`accent_strength` below 40 (it is passed to `StripTheme::active_fill`); `save_png` writes 24 bpp
BGR (WIC's PNG encoder turns 32 bpp into 24 bpp).

The cover colour and contrast code has its own tests in `fb2k-common\test\`.

## Source map

| File | Job |
| --- | --- |
| `src/component.cpp`, `version.h`, `guids.h` | Component identity, version, GUIDs |
| `src/hosts/tabs_core.h`, `.cpp` | The container logic shared by both UIs: tabs, switching, menus, auto-hide, follow playback |
| `src/hosts/container.cpp` | The Columns UI splitter |
| `src/hosts/dui_container.cpp` | The Default UI container element |
| `src/hosts/configure_dialog.h`, `.cpp` | The Configure dialog and the Rename dialog |
| `src/hosts/host_util.h` | Helpers for both hosts and the dialog: text conversion, menu text, icons, the colour picker |
| `src/model/settings.h` | Settings, tab extras and the automatic values |
| `src/model/codec.h`, `.cpp` | Storage of settings and tabs: versioned, keeps unknown fields |
| `src/model/cover_accent.h`, `colour.h` | Accent colour from the cover (forwarders to `fb2k-common`) |
| `src/model/font_size.h` | Point size behind a GDI font height (Fonts page Default) |
| `src/model/tab_order.h` | Pin groups: where pinned tabs go |
| `src/model/switch_rules.h` | Show only if and following playback: what counts as no text, which tab playback switches to |
| `src/model/help_link.h` | The help page's sections, its file URL and the browser's command line |
| `src/strip/strip_window.h`, `.cpp` | The strip: drawing, input, tooltips |
| `src/strip/strip_layout.h`, `.cpp` | Tab positions and overflow |
| `src/strip/hot_zone.h`, `.cpp` | The auto-hide hot zone |
| `src/platform/graphics.*` | Direct2D / DirectWrite factories and DPI |
| `src/platform/cover_hub.h` | The now-playing cover's colours (`fb2k-common`) |
| `src/platform/repaint.h` | Repainting a panel a switch has shown |
| `src/platform/window_rect.h` | Where a new panel's window really is |
| `src/platform/perf.*`, `logging.*`, `alloc_counter.cpp` | Performance log, console messages, allocation counting |
| `src/platform/com_ptr.h` | COM smart pointer |
| `foo_bettertabs.rc`, `resource.h` | Dialogs (style profile at the top) and their ids |
| `docs/foo_bettertabs.html` | The help page, shipped next to the DLL |

Settings are stored in a versioned format that keeps fields it does not know, so adding an option
does not break an existing layout.
