#include "ui/pages/menu_page.h"
#include "ui/pages/settings_page.h"
#include "ui/pages/ha_page.h"
#include "ui/pages/spotify_page.h"
#include "ui/pages/games/games_page.h"
#include "ui/widgets/carousel.h"

// To add a menu entry: pick an icon from ui/icons.h and add a line.
// 3rd field = page to open on Centre (nullptr = not built yet).
static const CarouselItem ITEMS[] = {
  {"Home Assistant", &ICON_HOME_ASSISTANT, &haPage},
  {"Spotify",        &ICON_SPOTIFY,         &spotifyPage},
  {"Games",          &ICON_GAMES,           &gamesPage},
  {"Settings",       &ICON_SETTINGS,        &settingsPage},
};
static Carousel carousel = {ITEMS, ITEM_COUNT(ITEMS), true};   // the home menu wraps

static void draw() { carouselDraw(carousel); }
static void onButton(Button b) { carouselHandle(carousel, b); }
static void onEnter() { carouselEnter(carousel); }

const Page menuPage = {"Menu", draw, onButton, onEnter};
