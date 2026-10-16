#pragma once

// Resource IDs, shared by foo_bettertabs.rc and the C++ side. This file is included by the
// resource compiler, so it must stay free of C++: #define only, no namespaces, no constexpr.
//
// IDC_STATIC (-1) comes from winres.h and is used for labels nobody needs to address. Control ids
// are unique across the Configure dialog and all its pages: the dialog finds a control by id on
// any page. One block per page, in tab order.

#define IDD_CONFIGURE 101
#define IDD_RENAME 102
// The Configure dialog's pages (tab order: page_ids in configure_dialog.cpp).
#define IDD_PAGE_STRIP 110
#define IDD_PAGE_LOOK 111
#define IDD_PAGE_HOVER 112
#define IDD_PAGE_COLOURS 113
#define IDD_PAGE_FONTS 114
#define IDD_PAGE_TABS 115
#define IDD_PAGE_ANIMATION 116
#define IDD_PAGE_PANELS 117
#define IDD_PAGE_INPUT 118
#define IDD_PAGE_VISIBILITY 119

// Configure
#define IDC_TABS 1000
// Where the pages go; never shown.
#define IDC_PAGE_HOST 1001
#define IDC_DEFAULTS 1002
#define IDC_PAGE_HELP 1003

// Strip
#define IDC_POSITION 1100
#define IDC_THICKNESS 1101
#define IDC_ROTATE 1102
#define IDC_SIZING 1103
#define IDC_ALIGN 1104
#define IDC_CHEVRON 1105
#define IDC_SHRINK 1106
#define IDC_MAX_WIDTH 1107
#define IDC_PAD_X 1108
#define IDC_PAD_Y 1109
#define IDC_SPACING 1110

// Look
#define IDC_CHIP 1200
#define IDC_CHIP_COLOUR 1201
#define IDC_CHIP_HEX 1202
#define IDC_CHIP_SWATCH 1203
#define IDC_CHIP_STRENGTH_AUTO 1204
#define IDC_CHIP_STRENGTH 1205
#define IDC_CHIP_STRENGTH_VALUE 1206
#define IDC_RADIUS 1207
#define IDC_ICONS_ONLY 1208
#define IDC_PIN_ICON 1209
#define IDC_INDICATOR 1210
#define IDC_LINE_WIDTH_AUTO 1211
#define IDC_LINE_WIDTH 1212
#define IDC_STRENGTH_AUTO 1213
#define IDC_STRENGTH 1214
#define IDC_STRENGTH_VALUE 1215

// Hover: the other tabs' column
#define IDC_HOVER_STYLE 1300
#define IDC_HOVER_COLOUR 1301
#define IDC_HOVER_HEX 1302
#define IDC_HOVER_SWATCH 1303
#define IDC_HOVER_TEXT 1304
#define IDC_HOVER_TEXT_HEX 1305
#define IDC_HOVER_TEXT_SWATCH 1306
#define IDC_HOVER_FILL_AUTO 1307
#define IDC_HOVER_FILL 1308
#define IDC_HOVER_FILL_VALUE 1309
#define IDC_HOVER_LINE_WIDTH_AUTO 1310
#define IDC_HOVER_LINE_WIDTH 1311
#define IDC_HOVER_LINE_AUTO 1312
#define IDC_HOVER_LINE 1313
#define IDC_HOVER_LINE_VALUE 1314
// Hover: the active tab's column
#define IDC_HOVER_ACTIVE_STYLE 1320
#define IDC_HOVER_ACTIVE_COLOUR 1321
#define IDC_HOVER_ACTIVE_HEX 1322
#define IDC_HOVER_ACTIVE_SWATCH 1323
#define IDC_HOVER_ACTIVE_TEXT 1324
#define IDC_HOVER_ACTIVE_TEXT_HEX 1325
#define IDC_HOVER_ACTIVE_TEXT_SWATCH 1326
#define IDC_HOVER_ACTIVE_FILL_AUTO 1327
#define IDC_HOVER_ACTIVE_FILL 1328
#define IDC_HOVER_ACTIVE_FILL_VALUE 1329
#define IDC_HOVER_ACTIVE_LINE_WIDTH_AUTO 1330
#define IDC_HOVER_ACTIVE_LINE_WIDTH 1331
#define IDC_HOVER_ACTIVE_LINE_AUTO 1332
#define IDC_HOVER_ACTIVE_LINE 1333
#define IDC_HOVER_ACTIVE_LINE_VALUE 1334

// Colours
#define IDC_ACCENT_SOURCE 1400
#define IDC_ACCENT_HEX 1401
#define IDC_ACCENT_SWATCH 1402
#define IDC_TEXT_CUSTOM 1403
#define IDC_TEXT_HEX 1404
#define IDC_TEXT_SWATCH 1405
#define IDC_ACTIVE_TEXT_CUSTOM 1406
#define IDC_ACTIVE_TEXT_HEX 1407
#define IDC_ACTIVE_TEXT_SWATCH 1408
#define IDC_BACKGROUND 1409
#define IDC_BACKGROUND_HEX 1410
#define IDC_BACKGROUND_SWATCH 1411
#define IDC_TINT 1412
#define IDC_TINT_VALUE 1413
#define IDC_TRANSPARENT 1414
#define IDC_TRANSPARENT_OPACITY 1415
#define IDC_TRANSPARENT_OPACITY_VALUE 1416

// Fonts. Each column of the fallback rows is consecutive (the code adds the row).
#define IDC_FONT_TEXT 1500
#define IDC_FONT_PICK 1501
#define IDC_FONT_CLEAR 1502
#define IDC_FALLBACK_TEXT1 1503
#define IDC_FALLBACK_TEXT2 1504
#define IDC_FALLBACK_TEXT3 1505
#define IDC_FALLBACK_PICK1 1506
#define IDC_FALLBACK_PICK2 1507
#define IDC_FALLBACK_PICK3 1508
#define IDC_FALLBACK_CLEAR1 1509
#define IDC_FALLBACK_CLEAR2 1510
#define IDC_FALLBACK_CLEAR3 1511

// Tabs
#define IDC_TAB_LIST 1600
#define IDC_MOVE_UP 1601
#define IDC_MOVE_DOWN 1602
#define IDC_REMOVE 1603
#define IDC_TAB_TITLE 1604
#define IDC_TAB_TITLE_HELP 1605
#define IDC_TAB_FORMAT 1606
#define IDC_TAB_ICON 1607
#define IDC_TAB_ICON_PREVIEW 1608
#define IDC_CHARMAP 1609
#define IDC_TAB_PIN 1610
#define IDC_TAB_HIDDEN 1611
#define IDC_TAB_SHOW_IF 1612
#define IDC_TAB_SWITCH_ON 1613
#define IDC_TAB_ON_STOP 1614
#define IDC_TAB_SWITCH_IF 1615

// Animation
#define IDC_SWITCH_ANIM 1700
#define IDC_SWITCH_MS 1701
#define IDC_HOVER_FADE 1702
#define IDC_HOVER_FADE_MS 1703
#define IDC_AH_ANIM 1704
#define IDC_AH_ANIM_MS 1705

// Panels
#define IDC_LAZY 1800
#define IDC_REMEMBER 1801

// Input
#define IDC_MIDDLE 1900
#define IDC_WHEEL 1901
#define IDC_DRAG 1902
#define IDC_CTRL_TAB 1903

// Visibility
#define IDC_VISIBILITY 2000
#define IDC_AH_MODE 2001
#define IDC_AH_HOT_ZONE 2002
#define IDC_AH_REVEAL 2003
#define IDC_AH_HIDE 2004
#define IDC_AH_LINGER 2005

// Rename
#define IDC_RENAME_TITLE 2100
#define IDC_RENAME_HELP 2101
#define IDC_RENAME_FORMAT 2102
