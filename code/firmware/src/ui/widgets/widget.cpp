#include <Arduino.h>
#include "ui/widgets/widget.h"
#include "ui/ui.h"

void widgetActivate(const char *label, const Page *target, void (*onSelect)())
{
  if (target)
    uiPush(target);
  else if (onSelect)
    onSelect();
  else
    Serial.printf("Open: %s (nothing attached yet)\n", label);
}
