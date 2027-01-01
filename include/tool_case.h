#ifndef GUARD_TOOL_CASE_H
#define GUARD_TOOL_CASE_H

#include "global.h"

bool8 ToolCase_HasTool(u16 itemId);
bool8 ToolCase_HasSpace(void);
bool8 ToolCase_AddTool(u16 itemId);
bool8 ToolCase_RemoveTool(u16 itemId);

#endif // GUARD_TOOL_CASE_H
