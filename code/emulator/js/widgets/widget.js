// Shared by the widgets (ui/widgets/widget).
function widgetActivate(label, target, onSelect) {
  if (target) uiPush(target);
  else if (onSelect) onSelect();
  else console.log(`Open: ${label} (nothing attached yet)`);
}
