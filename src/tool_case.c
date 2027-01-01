#include "global.h"
#include "gflib.h"
#include "bag.h"
#include "event_data.h"
#include "event_object_lock.h"
#include "item.h"
#include "item_menu.h"
#include "item_use.h"
#include "list_menu.h"
#include "menu.h"
#include "menu_indicators.h"
#include "new_menu_helpers.h"
#include "script.h"
#include "strings.h"
#include "task.h"
#include "tool_case.h"
#include "constants/items.h"
#include "constants/songs.h"

// The TOOL CASE is a KEY ITEM that holds the field move items (FLASHLIGHT, CHAINSAW, FLIGHT PASS,
// EXOSKELETON, KYOGRE BOAT, IRON GLOVES and AQUA ASCENDER). The tools have no item slots: each one
// is a flag, and the functions in item.c (CheckBagHasItem, AddBagItem...) treat it as any other item.
// Like the TM CASE, it's received automatically along with the first tool.

#define NUM_TOOLS (LAST_FIELD_MOVE_ITEM - FIRST_FIELD_MOVE_ITEM + 1)
#define TOOL_FLAG(itemId) (FLAG_TOOL_CASE_FLASHLIGHT + ((itemId) - FIRST_FIELD_MOVE_ITEM))

#define LIST_LEFT          18
#define LIST_TOP           1
#define LIST_WIDTH         11
#define LIST_MAX_ROWS      (NUM_TOOLS + 1)
#define LIST_MAX_ROWS_BAG  6 // The description is shown below the list

#define BASE_BLOCK_FIELD   0x038
#define BASE_BLOCK_BAG     0x20A

// Tiles and palette of the frame of the BAG's context menus. See InitBagWindows
#define BAG_FRAME_TILE     0x064
#define BAG_FRAME_PALETTE  14

#define TAG_SCROLL_ARROWS  110

struct ToolCaseList
{
    struct ListMenuItem items[LIST_MAX_ROWS];
    u16 scroll;
    u16 row;
    u8 count;
    u8 maxShowed;
    u8 windowId;
    u8 listTaskId;
    u8 arrowsTaskId;
    bool8 inField;
};

static EWRAM_DATA struct ToolCaseList *sList = NULL;
static EWRAM_DATA u16 sLastUsedTool = ITEM_NONE; // Where the cursor starts

static void OpenToolList(bool8 inField);
static void CloseToolList(void);
static void ToolList_MoveCursorFunc(s32 itemId, bool8 onInit, struct ListMenu *list);
static void Task_ToolList_HandleInput(u8 taskId);
static void ExitToolCase(u8 taskId, bool8 inField);

bool8 ToolCase_HasTool(u16 itemId)
{
    return FlagGet(TOOL_FLAG(itemId));
}

bool8 ToolCase_HasSpace(void)
{
    return CheckBagHasItem(ITEM_TOOL_CASE, 1) || CheckBagHasSpace(ITEM_TOOL_CASE, 1);
}

bool8 ToolCase_AddTool(u16 itemId)
{
    if (!CheckBagHasItem(ITEM_TOOL_CASE, 1) && !AddBagItem(ITEM_TOOL_CASE, 1))
        return FALSE;
    FlagSet(TOOL_FLAG(itemId));
    return TRUE;
}

bool8 ToolCase_RemoveTool(u16 itemId)
{
    if (!ToolCase_HasTool(itemId))
        return FALSE;
    FlagClear(TOOL_FLAG(itemId));
    return TRUE;
}

// Opens the list of tools over the BAG or, with SELECT, over the field
void FieldUseFunc_ToolCase(u8 taskId)
{
    bool8 inField = gTasks[taskId].data[3];

    sList = Alloc(sizeof(*sList));
    if (sList == NULL)
    {
        ExitToolCase(taskId, inField);
        return;
    }
    OpenToolList(inField);
    gTasks[taskId].func = Task_ToolList_HandleInput;
}

static void OpenToolList(bool8 inField)
{
    struct WindowTemplate window;
    struct ListMenuTemplate template;
    u16 itemId;
    u8 selected = 0;

    sList->inField = inField;
    sList->count = 0;
    for (itemId = FIRST_FIELD_MOVE_ITEM; itemId <= LAST_FIELD_MOVE_ITEM; itemId++)
    {
        if (!ToolCase_HasTool(itemId))
            continue;
        if (itemId == sLastUsedTool)
            selected = sList->count;
        sList->items[sList->count].label = ItemId_GetName(itemId);
        sList->items[sList->count].index = itemId;
        sList->count++;
    }
    sList->items[sList->count].label = gText_Cancel;
    sList->items[sList->count].index = LIST_CANCEL;
    sList->count++;

    sList->maxShowed = sList->count;
    if (!inField && sList->maxShowed > LIST_MAX_ROWS_BAG)
        sList->maxShowed = LIST_MAX_ROWS_BAG;

    sList->scroll = 0;
    sList->row = selected;
    if (selected >= sList->maxShowed)
    {
        sList->scroll = selected - (sList->maxShowed - 1);
        sList->row = sList->maxShowed - 1;
    }

    window.bg = 0;
    window.tilemapLeft = LIST_LEFT;
    window.tilemapTop = LIST_TOP;
    window.width = LIST_WIDTH;
    window.height = sList->maxShowed * 2;
    window.paletteNum = 15;
    window.baseBlock = inField ? BASE_BLOCK_FIELD : BASE_BLOCK_BAG;
    sList->windowId = AddWindow(&window);
    if (inField)
    {
        LoadStdWindowFrameGfx();
        DrawStdWindowFrame(sList->windowId, FALSE);
    }
    else
    {
        SetBgTilemapPalette(1, 0, 14, 30, 6, 1); // As when no item is selected
        ScheduleBgCopyTilemapToVram(1);
        DrawStdFrameWithCustomTileAndPalette(sList->windowId, FALSE, BAG_FRAME_TILE, BAG_FRAME_PALETTE);
    }

    template.items = sList->items;
    template.moveCursorFunc = ToolList_MoveCursorFunc;
    template.itemPrintFunc = NULL;
    template.totalItems = sList->count;
    template.maxShowed = sList->maxShowed;
    template.windowId = sList->windowId;
    template.header_X = 0;
    template.item_X = 8;
    template.cursor_X = 0;
    template.upText_Y = 2;
    template.cursorPal = 2;
    template.fillValue = 1;
    template.cursorShadowPal = 3;
    template.lettersSpacing = 0;
    template.itemVerticalPadding = 2;
    template.scrollMultiple = LIST_NO_MULTIPLE_SCROLL;
    template.fontId = FONT_NORMAL;
    template.cursorKind = 0;
    sList->listTaskId = ListMenuInit(&template, sList->scroll, sList->row);

    sList->arrowsTaskId = TASK_NONE;
    if (sList->count > sList->maxShowed)
    {
        sList->arrowsTaskId = AddScrollIndicatorArrowPairParameterized(
            SCROLL_ARROW_UP,
            LIST_LEFT * 8 + LIST_WIDTH * 4,
            LIST_TOP * 8,
            (LIST_TOP + sList->maxShowed * 2) * 8,
            sList->count - sList->maxShowed,
            TAG_SCROLL_ARROWS,
            TAG_SCROLL_ARROWS,
            &sList->scroll);
    }
    CopyWindowToVram(sList->windowId, COPYWIN_GFX);
    ScheduleBgCopyTilemapToVram(0);
}

static void CloseToolList(void)
{
    if (sList->arrowsTaskId != TASK_NONE)
        RemoveScrollIndicatorArrowPair(sList->arrowsTaskId);
    DestroyListMenuTask(sList->listTaskId, NULL, NULL);
    if (sList->inField)
    {
        ClearStdWindowAndFrame(sList->windowId, FALSE);
    }
    else
    {
        ClearStdWindowAndFrameToTransparent(sList->windowId, FALSE);
        ClearWindowTilemap(sList->windowId);
        PutWindowTilemap(0);
        PutWindowTilemap(1);
        SetBgTilemapPalette(1, 0, 14, 30, 6, 2); // As when an item is selected
        ScheduleBgCopyTilemapToVram(1);
    }
    RemoveWindow(sList->windowId);
    ScheduleBgCopyTilemapToVram(0);
    FREE_AND_SET_NULL(sList);
}

static void ToolList_MoveCursorFunc(s32 itemId, bool8 onInit, struct ListMenu *list)
{
    if (!onInit)
        PlaySE(SE_SELECT);
    if (!sList->inField)
        Bag_ShowItemIconAndDescription(itemId == LIST_CANCEL ? ITEM_TOOL_CASE : itemId);
}

static void Task_ToolList_HandleInput(u8 taskId)
{
    bool8 inField = sList->inField;
    s32 input = ListMenu_ProcessInput(sList->listTaskId);

    ListMenuGetScrollAndRow(sList->listTaskId, &sList->scroll, &sList->row);
    switch (input)
    {
    case LIST_NOTHING_CHOSEN:
        break;
    case LIST_CANCEL:
        PlaySE(SE_SELECT);
        CloseToolList();
        ExitToolCase(taskId, inField);
        break;
    default:
        PlaySE(SE_SELECT);
        CloseToolList();
        sLastUsedTool = input;
        gSpecialVar_ItemId = input;
        FieldUseFunc_FieldMoveItem(taskId);
        break;
    }
}

static void ExitToolCase(u8 taskId, bool8 inField)
{
    if (!inField)
    {
        Task_ReturnToBagFromContextMenu(taskId);
    }
    else
    {
        DestroyTask(taskId);
        ClearPlayerHeldMovementAndUnfreezeObjectEvents();
        UnlockPlayerFieldControls();
    }
}
