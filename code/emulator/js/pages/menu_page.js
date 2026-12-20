// Menu (home)
const menuItems = [
  { label: "Home Assistant", icon: ICON_HOME_ASSISTANT, target: haPage },
  { label: "Spotify", icon: ICON_SPOTIFY, target: spotifyPage },
  { label: "Games", icon: ICON_GAMES, target: gamesPage },
  { label: "Settings", icon: ICON_SETTINGS, target: settingsPage },
];
const menuCarousel = makeCarousel(menuItems, menuItems.length, true);
const menuPage = {
  name: "Menu",
  draw() { carouselDraw(menuCarousel); },
  onButton(b) { carouselHandle(menuCarousel, b); },
};
