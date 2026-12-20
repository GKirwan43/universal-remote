#include "ui/pages/ha_page.h"
#include "ui/widgets/list.h"
#include "ui/widgets/loader.h"
#include "ui/widgets/modal.h"
#include "ui/anim/anim.h"
#include "drivers/sound.h"
#include "net/ha_client.h"
#include "net/wifi_mgr.h"
#include <vector>

static constexpr uint32_t WAIT_CHECK_MS = 1000;   // while waiting for Wi-Fi or setup

enum class Job : uint8_t { None, Loading, Toggling };

static Job job;                           // what we're waiting on HA for
static bool waiting;                      // can't load yet (not set up / no Wi-Fi): goes as soon as it can
static bool loadPending;                  // a toggle was still running when the page opened
static std::vector<HaGroup> groups;
static std::vector<ListItem> rows;        // labels point into `groups`
static String allIds;                     // every group, comma separated
static List list = {nullptr, 0};

static void load()
{
  const char *why = !haConfigured()  ? "Home Assistant not set up. Set it up in the web app."
                    : !wifiConnected() ? "No Wi-Fi."
                                       : nullptr;
  waiting = why != nullptr;
  if (waiting)
  {
    modalShow(why, true);
    return;
  }
  modalClear();
  job = Job::Loading;
  loadPending = !haGroupsStart();
}

static void loaded()
{
  groups = haGroups();
  if (groups.empty())
  {
    modalShow("No groups in Home Assistant. Make one under Settings > Helpers.", true);
    return;
  }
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
}

static void toggleSelected()
{
  const String &ids = list.sel == 0 ? allIds : groups[list.sel - 1].id;
  if (!wifiConnected())
    modalShow("No Wi-Fi.");
  else if (haToggleStart(ids))
    job = Job::Toggling;
}

// Called every frame: picks up the answer to whatever we asked HA.
static void poll()
{
  if (waiting)
  {
    load();
    animRequestFrameIn(waiting ? WAIT_CHECK_MS : 0);
    return;
  }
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
    modalShow(haJobError(), was == Job::Loading);   // nothing to show without the groups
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
  if (job != Job::None)              // loading the groups or waiting on a toggle
    loaderDraw("Loading...");
  else
    listDraw(list);
}

static void onButton(Button b)
{
  if (job != Job::None)                   // one request at a time
    return;
  if (b == BTN_CENTRE)
    toggleSelected();
  else
    listHandle(list, b);
}

static void onEnter()
{
  job = Job::None;                        // an answer still on its way from last time is ignored
  list.count = 0;
  load();
}

const Page haPage = {"Home Assistant", draw, onButton, onEnter};
