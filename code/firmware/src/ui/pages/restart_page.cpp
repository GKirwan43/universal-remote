#include "ui/pages/restart_page.h"
#include "ui/widgets/modal.h"
#include "drivers/restart.h"

static void draw() { modalBox({"Restart the remote?"}, "Restart"); }

static void onButton(Button b)
{
  if (b == BTN_CENTRE)
    restartDevice();
}

const Page restartPage = {"Restart", draw, onButton, nullptr};
