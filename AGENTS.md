# AGENTS.md - foo_bettertabs

## Build, test, package

- Build: `cmd //c build.bat Release x64` and `cmd //c build.bat Release Win32`. Read
  `build.log` / `build-Win32.log`. The build fails on post-Windows 7 imports on purpose.
- Tests: `cd test && cmd //c build_tests.bat` (codec, tab order, switching rules, strip layout,
  strip render, WM_SHOWWINDOW, z-order, paint on show). Results in `test/tests.out`; every EXIT code must be 0.
- Package: `cmd //c package.bat` -> `dist/foo_bettertabs.fb2k-component` (x86 at the root, x64
  in `x64/`) and `dist/symbols/*.pdb`. Version in `src/version.h`.
- Cover colour and contrast come from `../fb2k-common` (shared with Enhanced Playlist Tabs, Media
  Bar and foo_onscreendisplay); change them there.
- Enhanced Playlist Tabs shares the strip, settings, Configure dialog and hosts (`TabsCore` here,
  `SwitcherCore` there; index-based here, keyed there). Codec field ids differ; each keeps its own.

## Things to know

### Showing a tab's panel

Show and hide panel windows with `ShowWindow`, never `SWP_SHOWWINDOW` (Columns UI splitters show
their children only from `WM_SHOWWINDOW`; a splitter tab stayed empty before 0.5.1).
`TabsCore::activate`; `test/showwindow_test.cpp`. The strip and hot zone may keep using SWP flags.

After the show, `invalidate_shown_panel` (`src/platform/repaint.h`) invalidates the panel and every
visible `WS_CLIPCHILDREN` window in it. A host window covered by its own child gets no `WM_PAINT`
from `ShowWindow`, and foo_vis_avs 0.0.9 starts rendering from that paint. Don't use
`RDW_INTERNALPAINT`: foobar2000's main loop peeks with `PM_NOREMOVE`, which drops a paint that has
no update region. BT repaints the same way when it is shown itself (`WM_WINDOWPOSCHANGED` with
`SWP_SHOWWINDOW`, the DUI visibility notification). That repaint is posted, because a CUI splitter
shows its children before it is visible itself. Test: `test/paint_test.cpp`.

### Size limits

`TabsCore::compute_limits`: min = largest min, max = **largest** max of the created tabs (unlike
Columns UI's Tab stack, 0.5.4). A page whose max is smaller than the container sits at its max size
at the top left (`TabsCore::child_rect`). Uncreated tabs do not count.

### Strip paint failures and first-paint cost

- A failed paint fills the background and retries at most twice, then waits for the next resize
  or update; the first failure is logged (`on_strip_paint_failed`). Never invalidate on every
  failure (it starves `WM_TIMER`).
- `sync_size()` re-reads `GetClientRect` in `WM_SIZE` and `WM_PAINT` (the strip once kept 0 x 0).
- The first `BindDC` costs about 20 ms (cold Direct2D init, once per process). The switch log
  shows it in the worst-paint breakdown; it is not a switch cost.

### Auto-hide windows must stay the topmost children

The hot zone and overlay strip must stay above every panel window. `SetParent` back into the
container and a panel's own `SetWindowPos(HWND_TOP)` bury them with no message and no
`EVENT_OBJECT_REORDER`. `TabsCore` watches `EVENT_OBJECT_PARENTCHANGE` (one out-of-context hook
per process, only while a hot zone exists) and re-raises in `WM_SETCURSOR` as a fallback (fixed in
0.5.3). `test/zorder_test.cpp` needs `test/compat.manifest` (layered children need Windows 8+).

### Divider colour in Columns UI

`TabsCore::fill_background` paints `HostColours::layout` for a child's DC (the gaps between
transparent splitter panels) and the panel background only for our own DC. The value copies
Columns UI's layout background (RGB(51, 51, 51) dark, `COLOR_BTNFACE` light; `host_colours`);
update it if Columns UI changes. The divider width is Columns UI's own setting: don't add a second
one. Default UI leaves `layout` unset (falls back to the panel background).

### Selection and block drag (0.6)

- Strip items have no keys: the selection is a flag per item and the Shift anchor is an index.
  `set_items` with a different tab count clears the selection (the indices under it moved), and
  any change of the active tab resets the anchor to it. Ctrl/Shift+click takes the focus and
  `clear_selection` gives it back; `WM_KILLFOCUS` ends the selection; the active tab in the
  selection is outlined regardless of `UISF_HIDEFOCUS`. Same design as
  Enhanced Playlist Tabs 1.3.1; `test/render_test.cpp` `selection_test` covers it.
  `set_labels` keeps the selection by index, so after a reorder the host must rebuild the strip in
  the new order (`TabsCore::on_strip_reorder_block` does) and the selection follows the moved tabs.
- A drag of a selected tab moves the whole selection; each item remembers `Item::drag_origin` so Esc
  can restore the order. The end reports `on_strip_reorder_block(moved, neighbour, before)` with
  original indices. Drags stay inside the visible window (`StripLayout::group_of`).
- Esc during a drag is caught by a short timer polling `GetAsyncKeyState` (the strip has no focus
  while capturing); the timer runs only while dragging.
- The strip background is exactly the host background (no dark-mode lift).
- Tab / outlined-tab indicators share `tab_shape()` with Enhanced Playlist Tabs; keep them in sync.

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
  (`StripLayoutInput::pinned_start`/`pinned_end`); a pinned tab without an icon gets
  `StripWindow::pin_glyph()` unless `Settings::pin_icon` is off.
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
  hand. `activate()` ignores a tab that is not shown while the shown one still is (it used to
  blank the container).

### Following playback

- `TabExtra::switch_on` (never, playback starts, every track), `switch_on_stop` and `switch_if`
  (Only if, compiled once per text into `Tab::switch_if_script`). Field 11 replaced field 7, the
  old when-playback-starts flag: it is still written (as `switch_on != never`) for older builds,
  and read only when 11 is missing or holds a value from a newer build.
- `PlaybackWatch` posts `started` for the first track of playback the user started (play, next,
  previous, a double click: `on_playback_starting` with any command but resume), at
  `on_playback_new_track`, so the title formatting has the track. Every other track is
  `new_track`: the next one of a playlist, the session resumed at startup. Stopping to start
  another track (`stop_reason_starting_another`) is no stop.
- The rules are pure (`switch_rules.h`, `switch_test`): shown tabs whose `switch_on` (or
  `switch_on_stop`) fits the event take part, minus those whose Only if gives no text (only track
  events look at it). Rank 1 with a set Show only if or Only if, else 0; the best rank wins, the
  active tab if it is among them, else the first. Several tabs may share an event (the dialog
  used to allow one).
- `on_playback` picks the target after the conditions ran and before the active tab's neighbour
  would take over: when a track hides the shown tab and switches to another, only that one is
  created (lazy children).

### Title formatting without a track

Never `titleformat_object::run(nullptr, ...)` (crashes; fixed in 0.6.2). `format_playing` (titles,
Show only if, Only if) passes `NoTrackHook`: with no track, fields are empty, and a blank title falls
back to the panel's name.

### Dialog labels in dark mode

Change a label's text or enabled state only through `set_label` / `enable` in
`configure_dialog.cpp` (`repaint_behind`); plain `SetWindowText` / `EnableWindow` piles text up
in dark mode (fixed in 0.6.1).

### Hover styles (Hover page)

- `Settings::hover_*` style the tabs other than the active one, `active_hover_*` the active tab
  (`StripWindow::hover_mark(active)`; same code as foo_enhancedplaylisttabs). `HoverStyle::plain`
  (active only, the default) is the old wash folded into the tab's own fill. `draw_tab` draws the
  mark (fill, outline via `fill_shape`, or underline) over the tab's own fill. The Hover page
  shows both sets side by side ("Other tabs" | "Active tab"): one control set each (`HoverSet` in
  `hover_sets`: `HoverFields` + `HoverIds`, `IDC_HOVER_*` and `IDC_HOVER_ACTIVE_*`);
  `hover_to_controls` / `hover_from_controls` / `hover_values` / `hover_enabled` run per set.
  The fade is shared by both sets and sits on the Animation page.
- The title of a hovered tab: `hover_text` / `active_hover_text` (`HoverText`: brighten,
  unchanged, the hover colour, a custom colour in `*_hover_text_argb`). Brighten is "to the full
  text colour" for the others and "lighter in OKLab, towards white" for the active tab. Up to 0.9
  the active tab had a bool (`s_active_hover_lighten`); the codec still writes it (brighten = 1)
  before `s_active_hover_text`, which wins.
- Text colours (Colours page): `custom_text` / `text_argb` for the other tabs (else the theme's
  text dimmed), `custom_active_text` / `active_text_argb` for the active tab and, when set, the
  selected tabs. Picked colours (these and the custom hover title) skip the strong-fill contrast
  rescue in `draw_tab` (`chosen`): the user asked for that colour.
- Automatic fill strength (`accent_strength` 0) for a pill or tab is `auto_fill_dark` /
  `auto_fill_light` (`settings.h`, 50 and 40 %; was 30 and 26). Both are at or above
  `strong_fill`, so the active title is checked for contrast against the fill. The Look page's
  slider rests on the matching value (`ConfigureState::dark`). Tests that need the title as drawn
  set `accent_strength` below 40 (the render tests pass it to `StripTheme::active_fill`).
- Transparent background (Colours page): the strip caches the parent's background
  (`DrawThemeParentBackground`) and refetches it on erase, move, size, theme-background changes
  and on any `WM_PAINT` whose rectangle is not inside what the strip invalidated itself
  (`StripWindow::invalidate` keeps `own_dirty_`; never call `InvalidateRect(wnd_, ...)` directly
  in the strip). So a host that repaints its background and invalidates its children without
  `RDW_ERASE` is picked up; a host that never invalidates them can't be. `TabsCore`'s erase
  handler forwards it to the host. Not for the layered auto-hide strip.
- `transparent_opacity` (Colours page, 0 = fully transparent): the strip's background at that
  alpha over the backdrop, one `FillRectangle` of the dirty rect in `render`. `render_test`
  `transparent_test` covers the reuse, the refetch without an erase (real `WM_PAINT`s: the parent
  is shown layered at alpha 1), the opacity and the text colours.
- The Fonts page's Default shows the host size read back from whole pixels with
  `tenths_from_pixels` (`src/model/font_size.h`): 11 px at 96 DPI is 8 pt, not 8.3.
- The fade keeps a `hover_level` per `Item` (so it moves with reorders) and is read only while
  `hover_fading_`; otherwise `index == hover_` decides. Anything that resets `hover_` on an item
  change must call `stop_hover_fade()`.
- `render_test` `hover_test` checks each style by pixels and writes `test/out/hover_96.png`. In
  tests, pump only `WM_TIMER` for the strip: the real pointer is elsewhere, and a posted
  `WM_MOUSELEAVE` ends the hover.
- Chips (Look page): `chip_colour` (`ChipColour`: neutral ("Text colour") = the strip's text
  colour, a grey wash, accent = whatever the accent source gives, the cover's colour too, custom =
  `chip_argb`) and `chip_strength` (0 = `auto_chip_dark` / `auto_chip_light`, 18 and 15 %; else
  2-100). The active chip (underline, text only) adds half its strength, at least half the hover
  wash, so it shows at any strength. `StripWindow::chip_fill` / `chip_fill_alpha`; from
  `strong_fill` on the title is checked for contrast against the chip unless it is a picked colour.
- Ticking an Automatic box puts its slider (or line width) back on the automatic value
  (`on_command`).
- Pages (tab order = `page_ids` / `page_names` in `configure_dialog.cpp`): Strip, Look, Hover,
  Colours, Fonts, Tabs, Animation, Panels, Input, Visibility. Layout rules are the style profile
  at the top of the `.rc`; strengths are all 2-100 %.
- Tooltips: the `tips` table in `configure_dialog.cpp` (control id, text); `create_tips` adds each
  to its control, to the label before it (a static ending in a colon) and as an area of the page,
  because a disabled control gets no mouse messages. A new setting that is not obvious gets a row.
- The Configure dialog is modeless when the container has a window (strip menu, Default UI edit
  menu): `run_configure(parent, true)` -> `open_configure_dialog`, so the strip can be hovered and
  used while it is open. It owns its state copy, is always live, registers with
  `modeless_dialog_manager` and deletes itself; OK / Cancel (or its owner closing) reach
  `TabsCore::configure_closed`, which applies the result or `configure_original_` (tabs removed
  on the Tabs page are destroyed only on OK). `configure_wnd_` pins an auto-hidden strip, makes a
  second Configure focus the open dialog, turns off drag reorder (`strip_settings`) and greys the
  menu items that change tabs or settings behind it (hide, rename, move, show hidden tab,
  Appearance, the edit-mode items); middle-click does nothing. `on_destroy` closes the dialog
  quietly (`close_configure_dialog`, no callback). Columns UI's Layout page stays modal
  (`show_config_popup`, it reads `get_config` after).
- Pages are `IDD_PAGE_STRIP + i`, so the ids stay consecutive: Strip, Look, Hover, Colours, Fonts,
  then the rest.
- `save_png` in `render_test` writes 24 bpp BGR (WIC's PNG encoder turns 32 bpp into 24 bpp).

## Performance

- A panel's window is created the first time its tab is shown (can be turned off). Inactive tabs are
  hidden and report themselves as not visible, so well-behaved panels do no work.
- A switch is one `DeferWindowPos` batch: show the new panel, hide the old one. Nothing else is moved
  or repainted.
- No timers, hooks or polling while idle. Auto-hide is event driven (`TrackMouseEvent`); a timer runs
  only while a delay is due, an animation plays, or a tab drag is in progress (to catch Esc).
- Only the strip is painted: double-buffered, dirty rectangles only, and no heap allocations in
  `WM_PAINT` (checked by the render test).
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
  clearing the selection), and that pinned tabs stay in view with their pin.
- `showwindow_test`, `zorder_test`: the window messages the tab switching relies on.
- `paint_test`: a panel shown by a tab switch gets `WM_PAINT` in a host window that its child
  covers, in a message loop that peeks like foobar2000's.

The cover colour and contrast code has its own tests in `fb2k-common\test\`.

## Source map

| File | Job |
| --- | --- |
| `src/component.cpp` | Component identity |
| `src/hosts/tabs_core.cpp` | The container logic shared by both UIs: tabs, switching, menus, auto-hide |
| `src/hosts/container.cpp` | The Columns UI splitter |
| `src/hosts/dui_container.cpp` | The Default UI container element |
| `src/hosts/configure_dialog.cpp` | The Configure dialog |
| `src/model/settings.cpp`, `codec.cpp` | Settings and their storage |
| `src/model/cover_accent.h`, `colour.h` | Accent colour from the cover (forwarders to `fb2k-common`) |
| `src/model/font_size.h` | Point size behind a GDI font height (Fonts page Default) |
| `src/model/tab_order.h` | Pin groups: where pinned tabs go |
| `src/model/switch_rules.h` | Show only if and following playback: what counts as no text, which tab playback switches to |
| `src/strip/strip_window.cpp` | The strip: drawing, input, tooltips |
| `src/strip/strip_layout.cpp` | Tab positions and overflow |
| `src/strip/hot_zone.cpp` | The auto-hide hot zone |
| `src/platform/` | Drawing, cover loading and decoding, timing and logging |

Settings are stored in a versioned format that keeps fields it does not know, so adding an option
does not break an existing layout.
