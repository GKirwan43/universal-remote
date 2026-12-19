#include "ui/pages/ha_page.h"
#include "ui/widgets/list.h"
#include "ui/widgets/loader.h"
#include "ui/widgets/message.h"
#include "ui/layout.h"
#include "ui/anim/anim.h"
#include "drivers/display.h"
#include "drivers/sound.h"
#include "net/ha_client.h"
#include "net/wifi_mgr.h"
#include <vector>

enum class Job : uint8_t { None, Loading, Toggling };

static bool configured;                   // checked on entry and on each press (not per frame: NVS read)
static Job job;                           // what we're waiting on HA for
static bool loadPending;                  // a toggle was still running when the page opened
static String message;                    // shown instead of the list (error / no groups)
static std::vector<HaGroup> groups;
static std::vector<ListItem> rows;        // labels point into `groups`
static String allIds;                     // every group, comma separated
static List list = {nullptr, 0};

static void load()
{
  message = "";
  if (!configured)
    return;
  if (!wifiConnected())
  {
    message = "No Wi-Fi.";
    return;
  }
  job = Job::Loading;
  loadPending = !haGroupsStart();
}

static void loaded()
{
  groups = haGroups();
  rows.clear();
  allIds = "";
  rows.push_back({"All"});
  for (const HaGroup &g : groups)
  {
    rows.push_back({g.name.c_str()});
    allIds += (allIds.length() ? "," : "") + g.id;
  }
  list.items = rows.data();
  list.count = rows.size();
  listReset(list);
  if (groups.empty())
    message = "No groups in Home Assistant. Make one under Settings > Helpers.";
}

static void toggleSelected()
{
  const String &ids = list.sel == 0 ? allIds : groups[list.sel - 1].id;
  if (!wifiConnected())
    message = "No Wi-Fi.";
  else if (haToggleStart(ids))
    job = Job::Toggling;
}

// Called every frame: picks up the answer to whatever we asked HA.
static void poll()
{
  if (job == Job::None)
    return;
  const HaJob s = haJobState();
  if (s == HaJob::Busy)
  {
    animRequestFrame();                   // keep redrawing until HA answers
    return;
  }
  const Job was = job;
  job = Job::None;
  if (was == Job::Loading && loadPending) // the old toggle finished: now load
  {
    load();
    animRequestFrame();
  }
  else if (s == HaJob::Failed)
  {
    message = haJobError();
    if (was == Job::Toggling)
      soundTone(220, 150);
  }
  else if (was == Job::Loading)
    loaded();
  else
    soundTone(1760, 40);                  // toggled
}

static void draw()
{
  poll();
  if (!configured)
    messageDraw("Home Assistant not set up. Set it up in the web app.");
  else if (job != Job::None)              // loading the groups or waiting on a toggle
    loaderDraw("Loading...");
  else if (message.length())
    messageDraw(message);
  else
    listDraw(list);
}

static void onButton(Button b)
{
  if (!configured)
  {
    configured = haConfigured();          // may have been set up on the website meanwhile
    if (configured)
      load();
    return;
  }
  if (job != Job::None)                   // one request at a time
    return;
  if (message.length())                   // Centre retries, anything else just dismisses
  {
    if (b == BTN_CENTRE || list.count == 0)
      load();
    else
      message = "";
    return;
  }
  if (b == BTN_CENTRE)
    toggleSelected();
  else
    listHandle(list, b);
}

static void onEnter()
{
  configured = haConfigured();
  list.count = 0;
  load();
}

const Page haPage = {"Home Assistant", draw, onButton, onEnter};
