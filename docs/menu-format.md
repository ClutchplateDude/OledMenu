# Menu Definition String Format

**Feature**: Menu System (002-menu-system)  
**Purpose**: Line-based, indentation-driven format for defining a complete menu (with submenus) as a static string in source code (e.g. PROGMEM). Parsed at initialization to build the menu tree.

---

## Format Overview

- **Line-based**: one logical item or directive per line.
- **Indentation**: hierarchy is indicated by leading spaces. More indentation = deeper in the tree (child of the previous less-indented line). Tabs are not accepted in indentation (see Parser Requirements).
- **Fields**: comma-separated. First token is the **type** keyword; then type-specific arguments (id, name, etc.).
- **Names and strings**: double-quoted; escape `"` as `\"` if needed.
- **Comment**: lines starting with `#` are ignored (optional for parser).

---

## Type Keywords and Mapping

| Keyword   | Spec entity        | Arguments              | Notes |
|-----------|--------------------|-------------------------|-------|
| `Menu`    | Root menu          | `id`, `"title"`         | First line; defines root menu id and title. |
| `Submenu` | SubmenuItem + Menu | `id`, `"name"`          | Child items follow, indented. |
| `Action`  | ActionMenuItem     | `id`, `"name"`          | Invokes callback on SELECT. |
| `Toggle`  | BooleanMenuItem    | `id`, `"name"`          | Toggles ON/OFF; callback with "id\|ON" or "id\|OFF". |
| `Integer` | NumericMenuItem   | `id`, `"name"`          | Signed 16-bit; callback with "id\|&lt;number&gt;". |
| `IntegerRanged` | RangedIntegerMenuItem | `id`, `"name"`, `min`, `max` | Whole number; UP/DOWN step the value by one, wrapping around at the limits (signed). Callback "id\|&lt;number&gt;" |
| `MultiInteger` | MultiIntegerMenuItem | `id`, `"name"`, `part` (1–4) | 1–4 grouped integers with unit suffixes edited part by part in place (optional leading `±` sign part). Callback `"id\|p1\|p2..."` (sign merged into first number, e.g. `"-76\|30\|0"`). |
| `Float`   | NumericMenuItem   | `id`, `"name"`          | Float; default decimal places (e.g. 2). Callback "id\|&lt;number&gt;". |
| `Select`  | ListMenuItem      | `id`, `"name"`          | Followed by indented `Option` lines. Callback "id\|&lt;option text&gt;". |
| `Option`  | (list option)      | `"text"`                | Only under `Select`; no id. Order defines index. |
| `Text`    | StringMenuItem    | `id`, `"name"`          | Case-sensitive; max 16 chars. |
| `TextUpper` | StringMenuItem  | `id`, `"name"`          | Case-insensitive (uppercase); max 16 chars. |
| `Label`   | LabelMenuItem     | `id`, `"text"`          | Display-only; no callback on SELECT. Can be focused for navigation. |

---

## Grammar (BNF-style)

```text
menu_def     := line (newline line)*
line         := indent type_keyword args
indent       := space*           ; indent level (in characters) determines the parent
type_keyword := "Menu" | "Submenu" | "Action" | "Toggle" | "Integer" | "IntegerRanged"
             | "MultiInteger" | "Float" | "Select" | "Option" | "Text" | "TextUpper" | "Label"
args         := type_specific   ; see below

; Type-specific arguments (comma-separated, optional trailing comma)
; Menu:    id , quoted_string
; Submenu: id , quoted_string
; Action:  id , quoted_string
; Toggle:  id , quoted_string
; Integer: id , quoted_string
; IntegerRanged: id , quoted_string , min , max
; MultiInteger:  id , quoted_string , part (',' part){0,3}
;   part := "±"                              ; optional sign part, first only, followed by a numeric part
;         | min , max , quoted_string        ; step defaults to 1; unit <= 3 bytes, no '|'
;         | min , max , step , quoted_string ; step >= 1, min <= max
; Float:   id , quoted_string
; Select:  id , quoted_string   (Option lines follow, indented)
; Option:  quoted_string
; Text:    id , quoted_string
; TextUpper: id , quoted_string
; Label:   id , quoted_string

quoted_string := '"' ([^"] | '\"')* '"'
```

**Parent-child rule**: A line with indent level N is a **child** of the nearest preceding line with indent level &lt; N. The root is the first line (usually `Menu`). `Submenu` starts a new submenu; its children (indented under it) are that submenu’s items. `Select`’s children are `Option` lines only.

---

## Example

```text
Menu, 1, "Main Menu"
  Submenu, 2, "Settings",
    Action, 3, "Option A"
    Action, 4, "Option B"
    Toggle, 5, "Motor enable"
    Integer, 6, "Motor speed"
    IntegerRanged, 24, "Hours", 0, 23
    MultiInteger, 25, "RA", 0, 23, "h", 0, 59, "m", 0, 59, "s"
    MultiInteger, 26, "DEC", ±, 0, 90, "°", 0, 59, "'", 0, 59, "\""
    Float, 7, "Threshold"
    Select, 8, "Motor mode"
      Option, "Off"
      Option, "Slow"
      Option, "Fast"
    TextUpper, 9, "Device name"
    Text, 10, "Location"
  Submenu, 11, "Servo",
    Action, 12, "Servo To 0"
    Action, 13, "Servo To 90"
    Action, 14, "Servo To 180"
    Submenu, 15, "Servo Settings"
      Integer, 16, "Angle"
      Integer, 17, "Speed"
  Submenu, 18, "About"
    Label, 19, "Version 1.0"
    Label, 20, "Copyright 2026"
    Label, 21, "All rights reserved"
  Action, 23, "Exit"
```

---

## Parser Requirements

- Parse from a **static string in source** (e.g. in PROGMEM); no file I/O.
- **Indentation**: count leading spaces per line to determine level; same or less indent = sibling or parent, more indent = child.
- **Tabs**: an item line indented with a tab (including a tab after spaces) is a parse error. A tab counts as one character but is displayed wider, so it would silently end the submenu it belongs to. `MenuParser::parse` fails and reports the line number and reason through its optional `Error` argument. Comment and blank lines may be tab-indented.
- **Ids**: globally unique; parser/caller ensures uniqueness.
- **Select**: collect consecutive indented `Option` lines after a `Select` line into that list item’s options (order = index 0, 1, …).
- **Submenu**: children of a `Submenu` line (until next same-or-less indent) form that submenu’s item list; RETURN is added automatically by the menu system.
- Parser builds `Menu` and `MenuItem` instances at initialization (one-time); allocation strategy (pre-allocated arrays, pool, or minimal heap) is defined in the implementation plan.

---

## Label Type

**Label** maps to **LabelMenuItem**: display-only text (e.g. "Version 1.0", "Copyright 2026"). It participates in UP/DOWN navigation but does not invoke the callback when selected; SELECT has no effect (or returns CONSUMED). No value to edit; setValueString is no-op or optionally updates the displayed text.
