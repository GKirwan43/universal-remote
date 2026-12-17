#pragma once
#include "ui/page.h"

// Shared pieces for the ui/widgets.

// Number of entries in a static item array.
#define ITEM_COUNT(arr) ((int)(sizeof(arr) / sizeof((arr)[0])))

// Centre on an item: push `target` if set, else call `onSelect` if set, else log that nothing is attached.
void widgetActivate(const char *label, const Page *target, void (*onSelect)());
