#include "ui/pages/games/games_page.h"
#include "ui/pages/games/snake_page.h"
#include "ui/pages/games/flappy_page.h"
#include "ui/widgets/list.h"

// To add a game: write its page (with the screens in game_screens.h) and add a line.
static const ListItem ITEMS[] = {
  {"Snake", &snakePage, nullptr, &ICON_SM_SNAKE},
  {"Flappy Bird", &flappyPage, nullptr, &ICON_SM_BIRD},
};
static List list = {ITEMS, ITEM_COUNT(ITEMS)};

static void draw() { listDraw(list); }
static void onButton(Button b) { listHandle(list, b); }
static void onEnter() { listReset(list); }

const Page gamesPage = {"Games", draw, onButton, onEnter};
