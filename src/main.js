import "./styles.css";
import { libraryItems, sections } from "./data.js";
import { SelectionModel, filterLibrary } from "./navigation.js";

const app = document.querySelector("#app");
const rail = document.querySelector("#gameRail");
const heroTitle = document.querySelector("#heroTitle");
const heroDescription = document.querySelector("#heroDescription");
const heroEyebrow = document.querySelector("#heroEyebrow");
const heroMeta = document.querySelector("#heroMeta");
const artNumber = document.querySelector("#artNumber");
const clock = document.querySelector("#clock");
const itemCount = document.querySelector("#itemCount");
const railTitle = document.querySelector("#railTitle");
const sectionKicker = document.querySelector("#sectionKicker");
const playButton = document.querySelector("#playButton");
const detailsButton = document.querySelector("#detailsButton");
const sidePanel = document.querySelector("#sidePanel");
const panelClose = document.querySelector("#panelClose");
const panelEyebrow = document.querySelector("#panelEyebrow");
const panelTitle = document.querySelector("#panelTitle");
const panelContent = document.querySelector("#panelContent");
const toast = document.querySelector("#toast");
const toastTitle = document.querySelector("#toastTitle");
const toastMessage = document.querySelector("#toastMessage");
const searchOverlay = document.querySelector("#searchOverlay");
const searchInput = document.querySelector("#searchInput");

const state = {
  section: "home",
  panelOpen: false,
  searchOpen: false,
  panelHistory: [],
  panelFocusIndex: 0,
  libraryPaths: [
    { type: "Games", path: "Hdd1:\\Games", depth: 3 },
    { type: "Games", path: "Usb0:\\Games", depth: 4 },
    { type: "Apps", path: "Hdd1:\\Applications", depth: 3 },
  ],
  favorites: new Set(libraryItems.filter((item) => item.favorite).map((item) => item.id)),
};

const folderTree = {
  "": ["Hdd1:", "Usb0:", "Usb1:", "Usb2:"],
  "Hdd1:": ["Applications", "Content", "Games"],
  "Hdd1:\\Games": ["Arcade", "Disc games"],
  "Usb0:": ["Apps", "Games", "Homebrew"],
  "Usb0:\\Games": ["Xbox 360", "Xbox Live Arcade"],
  "Usb1:": ["Games"],
  "Usb2:": [],
};

const selection = new SelectionModel(filterLibrary(libraryItems, state.section));
let toastTimer;
let gamepadPrevious = [];
let axisCooldown = 0;

function renderRail({ animate = false } = {}) {
  if (animate) rail.classList.add("is-changing");
  rail.replaceChildren(
    ...selection.items.map((item, index) => {
      const card = document.createElement("button");
      card.className = `game-card art-${item.theme}${item.id === selection.selectedId ? " is-selected" : ""}`;
      card.dataset.id = item.id;
      card.setAttribute("role", "option");
      card.setAttribute("aria-selected", String(item.id === selection.selectedId));
      card.style.setProperty("--accent", item.accent);
      card.style.setProperty("--delay", `${index * 35}ms`);
      card.innerHTML = `
        <span class="game-card__art" aria-hidden="true">
          <span class="game-card__symbol">${item.number}</span>
          <span class="game-card__name">${item.shortTitle}</span>
        </span>
        <span class="game-card__body">
          <strong>${item.title}</strong>
          <small>${item.status}</small>
        </span>
        <span class="game-card__favorite" aria-label="Favorite">${state.favorites.has(item.id) ? "★" : ""}</span>
      `;
      card.addEventListener("mouseenter", () => selectItem(item.id));
      card.addEventListener("focus", () => selectItem(item.id));
      card.addEventListener("click", () => launchSelected());
      return card;
    }),
  );
  itemCount.textContent = String(selection.items.length);
  requestAnimationFrame(() => rail.classList.remove("is-changing"));
}

function renderHero(item = selection.current) {
  if (!item) return;
  app.dataset.theme = item.theme;
  app.style.setProperty("--accent", item.accent);
  heroEyebrow.textContent = item.type === "game" ? "Ready to play" : "System application";
  heroTitle.textContent = item.title;
  heroDescription.textContent = item.description;
  heroMeta.innerHTML = `<span>${item.meta[0]}</span><i></i><span>${item.meta[1]}</span>`;
  artNumber.textContent = item.number;
  playButton.querySelector("span:last-child").textContent = item.type === "game" ? "Play" : "Open";

  document.querySelectorAll(".game-card").forEach((card) => {
    const selected = card.dataset.id === item.id;
    card.classList.toggle("is-selected", selected);
    card.setAttribute("aria-selected", String(selected));
  });

  const selectedCard = rail.querySelector(`[data-id="${CSS.escape(item.id)}"]`);
  selectedCard?.scrollIntoView({ behavior: "smooth", block: "nearest", inline: "center" });
}

function selectItem(id) {
  const previous = selection.selectedId;
  const item = selection.select(id);
  if (item && previous !== item.id) renderHero(item);
}

function moveSelection(delta) {
  const previous = selection.selectedId;
  const item = selection.move(delta);
  if (item && previous !== item.id) renderHero(item);
}

function setSection(section) {
  if (section === "settings") {
    openSettings();
    return;
  }
  state.section = section;
  document.querySelectorAll(".nav__item").forEach((button) => {
    button.classList.toggle("is-active", button.dataset.section === section);
  });
  const filtered = filterLibrary(libraryItems, section);
  selection.setItems(filtered);
  const headings = {
    home: ["Jump back in", "Recently played"],
    games: ["Your collection", "All games"],
    apps: ["Console tools", "Applications"],
  };
  [sectionKicker.textContent, railTitle.textContent] = headings[section];
  renderRail({ animate: true });
  renderHero();
}

function changeSection(delta) {
  const navigable = sections.slice(0, 3);
  const current = navigable.indexOf(state.section);
  setSection(navigable[(current + delta + navigable.length) % navigable.length]);
}

function launchSelected() {
  const item = selection.current;
  if (!item) return;
  showToast(item.type === "game" ? `Launching ${item.title}` : `Opening ${item.title}`, "Native XEX launch hook will connect here");
  playButton.classList.add("is-pressed");
  window.setTimeout(() => playButton.classList.remove("is-pressed"), 260);
}

function toggleFavorite() {
  const item = selection.current;
  if (!item) return;
  if (state.favorites.has(item.id)) state.favorites.delete(item.id);
  else state.favorites.add(item.id);
  renderRail();
  renderHero(item);
  showToast(state.favorites.has(item.id) ? "Added to favorites" : "Removed from favorites", item.title);
}

function openDetails() {
  const item = selection.current;
  if (!item) return;
  panelEyebrow.textContent = item.type === "game" ? "Game options" : "Application options";
  panelTitle.textContent = item.title;
  panelContent.innerHTML = `
    <div class="panel-card art-${item.theme}" style="--accent:${item.accent}">
      <span>${item.number}</span><strong>${item.shortTitle}</strong>
    </div>
    <button class="setting-row"><span>Launch</span><small>default.xex</small></button>
    <button class="setting-row"><span>${state.favorites.has(item.id) ? "Remove favorite" : "Add favorite"}</span><small>Press X</small></button>
    <button class="setting-row"><span>View details</span><small>Title information</small></button>
  `;
  openPanel();
}

function openSettings() {
  panelEyebrow.textContent = "Quick settings";
  panelTitle.textContent = "Dashboard";
  panelContent.innerHTML = `
    <div class="setting-group">
      <button class="setting-row" data-setting="appearance"><span>Appearance</span><small>Dynamic · Dark</small></button>
      <button class="setting-row" data-setting="library"><span>Library folders</span><small>${state.libraryPaths.length} locations&nbsp;&nbsp;›</small></button>
      <button class="setting-row"><span>Network</span><small>Connected</small></button>
      <button class="setting-row"><span>Temperature</span><small>CPU 58°C · GPU 55°C</small></button>
      <button class="setting-row"><span>About xex-dashboard</span><small>Prototype 0.1</small></button>
    </div>
  `;
  panelContent.querySelector('[data-setting="library"]').addEventListener("click", openLibrarySettings);
  openPanel({ resetHistory: true });
}

function openLibrarySettings({ pushHistory = true } = {}) {
  if (pushHistory) state.panelHistory.push(openSettings);
  panelEyebrow.textContent = "Content discovery";
  panelTitle.textContent = "Library folders";
  panelContent.innerHTML = `
    <p class="panel-description">Choose exactly where xex-dashboard looks for games and applications.</p>
    <div class="setting-group path-actions">
      <button class="setting-row setting-row--primary" data-add-path="Games"><span><b>＋</b> Add games folder</span><small>Browse storage</small></button>
      <button class="setting-row setting-row--primary" data-add-path="Apps"><span><b>＋</b> Add apps folder</span><small>Browse storage</small></button>
    </div>
    <div class="path-list">
      ${state.libraryPaths.map((entry, index) => `
        <button class="setting-row path-row" data-path-index="${index}">
          <span><i class="path-type">${entry.type}</i><strong>${entry.path}</strong></span>
          <small>Depth ${entry.depth}&nbsp;&nbsp; ×</small>
        </button>
      `).join("")}
    </div>
    <button class="setting-row rescan-row" data-rescan><span>Rescan library now</span><small>Y</small></button>
  `;
  panelContent.querySelectorAll("[data-add-path]").forEach((button) => {
    button.addEventListener("click", () => openFolderPicker(button.dataset.addPath));
  });
  panelContent.querySelectorAll("[data-path-index]").forEach((button) => {
    button.addEventListener("click", () => {
      const [removed] = state.libraryPaths.splice(Number(button.dataset.pathIndex), 1);
      showToast("Folder removed", removed.path);
      openLibrarySettings({ pushHistory: false });
    });
  });
  panelContent.querySelector("[data-rescan]").addEventListener("click", () => {
    showToast("Scanning library", `${state.libraryPaths.length} configured locations`);
  });
  refreshPanelFocus();
}

function openFolderPicker(type, currentPath = "", { pushHistory = true } = {}) {
  if (pushHistory) state.panelHistory.push(() => openLibrarySettings({ pushHistory: false }));
  const folders = folderTree[currentPath] ?? [];
  panelEyebrow.textContent = `Add ${type.toLowerCase()} folder`;
  panelTitle.textContent = currentPath || "Choose storage";
  panelContent.innerHTML = `
    <div class="folder-location"><span>${currentPath || "Mounted devices"}</span><small>${folders.length} folder${folders.length === 1 ? "" : "s"}</small></div>
    ${currentPath ? `<button class="setting-row setting-row--primary" data-use-folder><span>Use this folder</span><small>A</small></button>` : ""}
    <div class="folder-list">
      ${folders.map((folder) => {
        const nextPath = currentPath ? `${currentPath}\\${folder}` : folder;
        return `<button class="setting-row folder-row" data-folder="${nextPath}"><span><b class="folder-icon"></b>${folder}</span><small>›</small></button>`;
      }).join("") || `<p class="empty-folder">No subfolders. You can select this location.</p>`}
    </div>
    <p class="browser-hint">B&nbsp;&nbsp;Back&nbsp;&nbsp;&nbsp;&nbsp; A&nbsp;&nbsp;Open or choose</p>
  `;
  panelContent.querySelector("[data-use-folder]")?.addEventListener("click", () => {
    const existing = state.libraryPaths.some((entry) => entry.type === type && entry.path === currentPath);
    if (!existing) state.libraryPaths.push({ type, path: currentPath, depth: 4 });
    showToast(existing ? "Folder already added" : `${type} folder added`, currentPath);
    state.panelHistory = [];
    openLibrarySettings({ pushHistory: true });
  });
  panelContent.querySelectorAll("[data-folder]").forEach((button) => {
    button.addEventListener("click", () => {
      state.panelHistory.push(() => openFolderPicker(type, currentPath, { pushHistory: false }));
      openFolderPicker(type, button.dataset.folder, { pushHistory: false });
    });
  });
  refreshPanelFocus();
}

function openPanel({ resetHistory = false } = {}) {
  if (resetHistory) state.panelHistory = [];
  state.panelOpen = true;
  sidePanel.classList.add("is-open");
  sidePanel.setAttribute("aria-hidden", "false");
  refreshPanelFocus();
}

function closePanel() {
  state.panelOpen = false;
  sidePanel.classList.remove("is-open");
  sidePanel.setAttribute("aria-hidden", "true");
  state.panelHistory = [];
}

function panelBack() {
  const previous = state.panelHistory.pop();
  if (previous) previous();
  else closePanel();
}

function panelRows() {
  return [...panelContent.querySelectorAll("button:not([disabled])")];
}

function refreshPanelFocus(index = 0) {
  const rows = panelRows();
  if (!rows.length) return;
  rows.forEach((row, rowIndex) => {
    row.addEventListener("focus", () => {
      state.panelFocusIndex = rowIndex;
    });
  });
  state.panelFocusIndex = Math.max(0, Math.min(index, rows.length - 1));
  rows[state.panelFocusIndex].focus({ preventScroll: true });
  app.scrollLeft = 0;
}

function movePanelFocus(delta) {
  const rows = panelRows();
  if (!rows.length) return;
  state.panelFocusIndex = (state.panelFocusIndex + delta + rows.length) % rows.length;
  rows[state.panelFocusIndex].focus({ preventScroll: true });
}

function openSearch() {
  if (state.panelOpen) closePanel();
  state.searchOpen = true;
  searchOverlay.classList.add("is-open");
  searchOverlay.setAttribute("aria-hidden", "false");
  window.setTimeout(() => searchInput.focus(), 100);
}

function closeSearch() {
  state.searchOpen = false;
  searchOverlay.classList.remove("is-open");
  searchOverlay.setAttribute("aria-hidden", "true");
  searchInput.value = "";
  selection.setItems(filterLibrary(libraryItems, state.section));
  renderRail();
  renderHero();
}

function showToast(title, message) {
  toastTitle.textContent = title;
  toastMessage.textContent = message;
  toast.classList.add("is-visible");
  window.clearTimeout(toastTimer);
  toastTimer = window.setTimeout(() => toast.classList.remove("is-visible"), 2600);
}

function updateClock() {
  clock.textContent = new Intl.DateTimeFormat(undefined, { hour: "2-digit", minute: "2-digit", hour12: false }).format(new Date());
}

function handleBack() {
  if (state.searchOpen) closeSearch();
  else if (state.panelOpen) panelBack();
}

function onKeyDown(event) {
  if (state.searchOpen) {
    if (event.key === "Escape") handleBack();
    return;
  }
  if (state.panelOpen) {
    const panelActions = {
      ArrowUp: () => movePanelFocus(-1),
      ArrowDown: () => movePanelFocus(1),
      Enter: () => panelRows()[state.panelFocusIndex]?.click(),
      Escape: handleBack,
      Backspace: handleBack,
    };
    if (panelActions[event.key]) {
      event.preventDefault();
      panelActions[event.key]();
    }
    return;
  }
  const actions = {
    ArrowLeft: () => moveSelection(-1),
    ArrowRight: () => moveSelection(1),
    Enter: launchSelected,
    Escape: handleBack,
    x: toggleFavorite,
    X: toggleFavorite,
    y: openSearch,
    Y: openSearch,
    q: () => changeSection(-1),
    e: () => changeSection(1),
    " ": launchSelected,
  };
  if (actions[event.key]) {
    event.preventDefault();
    actions[event.key]();
  }
}

function gamepadLoop(timestamp) {
  const pad = navigator.getGamepads?.()[0];
  if (pad) {
    const pressed = pad.buttons.map((button) => button.pressed);
    const edge = (index) => pressed[index] && !gamepadPrevious[index];
    if (edge(0)) {
      if (state.panelOpen) panelRows()[state.panelFocusIndex]?.click();
      else launchSelected();
    }
    if (edge(1)) handleBack();
    if (edge(2)) toggleFavorite();
    if (edge(3)) openSearch();
    if (edge(4)) changeSection(-1);
    if (edge(5)) changeSection(1);
    if (edge(9)) openSettings();

    if (timestamp > axisCooldown) {
      if (state.panelOpen && (edge(12) || pad.axes[1] < -0.65)) {
        movePanelFocus(-1);
        axisCooldown = timestamp + 180;
      } else if (state.panelOpen && (edge(13) || pad.axes[1] > 0.65)) {
        movePanelFocus(1);
        axisCooldown = timestamp + 180;
      } else if (!state.panelOpen && (edge(14) || pad.axes[0] < -0.65)) {
        moveSelection(-1);
        axisCooldown = timestamp + 180;
      } else if (!state.panelOpen && (edge(15) || pad.axes[0] > 0.65)) {
        moveSelection(1);
        axisCooldown = timestamp + 180;
      }
    }
    gamepadPrevious = pressed;
  }
  requestAnimationFrame(gamepadLoop);
}

document.querySelectorAll(".nav__item").forEach((button) => button.addEventListener("click", () => setSection(button.dataset.section)));
playButton.addEventListener("click", launchSelected);
detailsButton.addEventListener("click", openDetails);
panelClose.addEventListener("click", handleBack);
document.querySelector("#searchButton").addEventListener("click", openSearch);
searchOverlay.addEventListener("click", (event) => {
  if (event.target === searchOverlay) closeSearch();
});
searchInput.addEventListener("input", () => {
  selection.setItems(filterLibrary(libraryItems, state.section, searchInput.value));
  renderRail();
  if (selection.current) renderHero();
});
window.addEventListener("keydown", onKeyDown);
window.addEventListener("gamepadconnected", () => showToast("Controller connected", "Player one is ready"));

renderRail();
renderHero();
updateClock();
window.setInterval(updateClock, 15_000);
requestAnimationFrame(gamepadLoop);
