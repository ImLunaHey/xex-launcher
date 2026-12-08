import test from "node:test";
import assert from "node:assert/strict";
import { SelectionModel, filterLibrary } from "./navigation.js";

const items = [
  { id: "one", title: "One", subtitle: "First", type: "game" },
  { id: "two", title: "Two", subtitle: "Second", type: "game" },
  { id: "app", title: "Files", subtitle: "Browse", type: "app" },
];

test("selection stays within rail bounds", () => {
  const selection = new SelectionModel(items);
  selection.move(-1);
  assert.equal(selection.current.id, "one");
  selection.move(99);
  assert.equal(selection.current.id, "app");
});

test("filtering repairs an unavailable selection", () => {
  const selection = new SelectionModel(items, "app");
  selection.setItems(filterLibrary(items, "games"));
  assert.equal(selection.current.id, "one");
});

test("search matches title, subtitle, and type", () => {
  assert.deepEqual(filterLibrary(items, "home", "browse").map((item) => item.id), ["app"]);
  assert.deepEqual(filterLibrary(items, "home", "game").map((item) => item.id), ["one", "two"]);
});
