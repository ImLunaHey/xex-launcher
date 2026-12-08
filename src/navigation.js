export class SelectionModel {
  constructor(items, selectedId = items[0]?.id) {
    this.items = [...items];
    this.selectedId = selectedId;
    this.ensureValidSelection();
  }

  get index() {
    return this.items.findIndex((item) => item.id === this.selectedId);
  }

  get current() {
    return this.items[this.index] ?? null;
  }

  setItems(items, preferredId = this.selectedId) {
    this.items = [...items];
    this.selectedId = preferredId;
    this.ensureValidSelection();
    return this.current;
  }

  select(id) {
    if (!this.items.some((item) => item.id === id)) return this.current;
    this.selectedId = id;
    return this.current;
  }

  move(delta) {
    if (!this.items.length) return null;
    const nextIndex = Math.min(this.items.length - 1, Math.max(0, this.index + delta));
    this.selectedId = this.items[nextIndex].id;
    return this.current;
  }

  ensureValidSelection() {
    if (!this.items.length) {
      this.selectedId = null;
      return;
    }
    if (!this.items.some((item) => item.id === this.selectedId)) {
      this.selectedId = this.items[0].id;
    }
  }
}

export function filterLibrary(items, section, query = "") {
  const normalizedQuery = query.trim().toLowerCase();
  let result = items;

  if (section === "games") result = items.filter((item) => item.type === "game");
  if (section === "apps") result = items.filter((item) => item.type === "app");
  if (section === "home") result = items;

  if (normalizedQuery) {
    result = result.filter((item) =>
      [item.title, item.subtitle, item.type].some((value) => value.toLowerCase().includes(normalizedQuery)),
    );
  }

  return result;
}
