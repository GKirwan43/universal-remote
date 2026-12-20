// Games
const gamesItems = [{ label: "Snake", target: snakePage, icon: ICON_SM_SNAKE }];
const gamesList = makeList(gamesItems, gamesItems.length);
const gamesPage = {
  name: "Games",
  draw() { listDraw(gamesList); },
  onButton(b) { listHandle(gamesList, b); },
  onEnter() { listReset(gamesList); },
};
