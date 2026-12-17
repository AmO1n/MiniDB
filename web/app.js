const state = {
  tables: [],
  current: null,
  columns: [],
};

const $ = (id) => document.getElementById(id);

function el(tag, props = {}, ...children) {
  const node = document.createElement(tag);
  for (const [key, value] of Object.entries(props)) {
    if (key === "class") node.className = value;
    else if (key.startsWith("on")) node.addEventListener(key.slice(2), value);
    else if (value === true) node.setAttribute(key, "");
    else if (value !== false && value != null) node.setAttribute(key, value);
  }
  for (const child of children.flat()) {
    if (child == null) continue;
    node.append(child instanceof Node ? child : document.createTextNode(String(child)));
  }
  return node;
}

async function api(method, path, body) {
  const options = { method, headers: {} };
  if (body !== undefined) {
    options.headers["Content-Type"] = "application/json";
    options.body = JSON.stringify(body);
  }
  let response;
  try {
    response = await fetch(path, options);
  } catch {
    return { ok: false, message: "Cannot reach the MiniDB server. Is it running?", warnings: [] };
  }
  try {
    const data = await response.json();
    data.warnings = data.warnings || [];
    return data;
  } catch {
    return { ok: false, message: `Unexpected response from the server (HTTP ${response.status}).`, warnings: [] };
  }
}

let noticeTimer = null;
function notify(result) {
  const notice = $("notice");
  notice.className = "notice " + (result.ok ? "ok" : "error");
  notice.textContent = [result.message, ...result.warnings].filter(Boolean).join(" — ");
  notice.hidden = !notice.textContent;
  clearTimeout(noticeTimer);
  noticeTimer = setTimeout(() => (notice.hidden = true), result.ok ? 3000 : 6000);
}

function showStatus(target, result) {
  target.replaceChildren();
  const lines = [];
  if (result.message) lines.push(el("div", {}, result.message));
  for (const warning of result.warnings) lines.push(el("div", { class: "warning" }, warning));
  if (!lines.length) {
    target.hidden = true;
    return;
  }
  target.className = "status " + (result.ok ? "ok" : "error");
  target.append(...lines);
  target.hidden = false;
}

function isNull(value) {
  return String(value).toUpperCase() === "NULL";
}

function primaryKeyIndex() {
  return state.columns.findIndex((c) => c.primaryKey);
}

function renderGrid(container, headers, rows, { deletable = false } = {}) {
  container.replaceChildren();
  if (!rows.length) {
    container.append(el("div", { class: "grid-empty" }, "No rows."));
    return;
  }
  const keyIndex = deletable ? primaryKeyIndex() : -1;
  const width = Math.max(headers.length, ...rows.map((r) => r.length));
  const head = el("tr", {},
    Array.from({ length: width }, (_, i) => el("th", {}, headers[i] ?? `column ${i + 1}`)),
    keyIndex >= 0 ? el("th", {}) : null);
  const body = rows.map((row) =>
    el("tr", {},
      Array.from({ length: width }, (_, i) => {
        const value = row[i] ?? "";
        return el("td", { class: isNull(value) ? "null" : "" }, isNull(value) ? "NULL" : value);
      }),
      keyIndex >= 0
        ? el("td", { class: "actions" },
            el("button", {
              class: "button small danger",
              title: "Delete this row",
              onclick: () => deleteRow(row[keyIndex]),
            }, "Delete"))
        : null));
  container.append(el("table", { class: "grid" }, el("thead", {}, head), el("tbody", {}, body)));
}

function headersForQuery(command) {
  const match = command.match(/^\s*SELECT\s+(.*?)(?:\s+WHERE\b|\s+ORDER\s+BY\b|\s+LIMIT\b|$)/i);
  if (!match) return [];
  const list = match[1].trim();
  if (list === "*") return state.columns.map((c) => c.name);
  return list.split(",").map((name) => {
    const wanted = name.trim();
    const found = state.columns.find((c) => c.name.toUpperCase() === wanted.toUpperCase());
    return found ? found.name : wanted;
  });
}

async function loadTables(select) {
  const result = await api("GET", "/api/tables");
  const list = $("table-list");
  list.replaceChildren();
  if (!result.ok) {
    list.append(el("li", { class: "empty" }, result.message));
    return;
  }
  state.tables = result.tables;
  if (!state.tables.length) list.append(el("li", { class: "empty" }, "No tables yet."));
  for (const name of state.tables) {
    list.append(el("li", {},
      el("button", {
        class: name === state.current ? "active" : "",
        onclick: () => selectTable(name),
      }, name)));
  }
  if (select) await selectTable(select);
}

async function selectTable(name) {
  const result = await api("GET", "/api/tables/" + encodeURIComponent(name));
  if (!result.ok) {
    notify(result);
    return;
  }
  state.current = result.name;
  state.columns = result.columns;
  for (const button of $("table-list").querySelectorAll("button")) {
    button.classList.toggle("active", button.textContent === state.current);
  }
  $("empty-state").hidden = true;
  $("table-view").hidden = false;
  $("table-title").textContent = state.current;
  $("query-status").hidden = true;
  $("query-grid").replaceChildren();
  renderSchema();
  renderAddRow();
  renderExamples();
  await loadRows();
}

function renderSchema() {
  const indexed = state.columns.filter((c) => c.indexed).length;
  $("table-summary").textContent =
    `${state.columns.length} column${state.columns.length === 1 ? "" : "s"}` +
    (indexed ? `, ${indexed} indexed` : "");

  $("schema").replaceChildren(...state.columns.map((c) =>
    el("div", { class: "column-card" },
      el("div", { class: "column-name" }, c.name),
      el("div", { class: "badges" },
        el("span", { class: "badge type" }, c.type),
        c.primaryKey ? el("span", { class: "badge key" }, "primary key") : null,
        c.notNull && !c.primaryKey ? el("span", { class: "badge" }, "not null") : null,
        c.indexed ? el("span", { class: "badge indexed" }, "indexed") : null),
      el("div", { class: "column-actions" },
        c.indexed
          ? [
              el("button", { class: "button small", onclick: () => indexAction("rebuild", c.name) }, "Rebuild index"),
              el("button", { class: "button small danger", onclick: () => indexAction("drop", c.name) }, "Drop index"),
            ]
          : el("button", { class: "button small", onclick: () => indexAction("create", c.name) }, "Create index")))));
}

function renderAddRow() {
  $("add-row-fields").replaceChildren(...state.columns.map((c, i) =>
    el("label", {},
      `${c.name} (${c.type})`,
      el("input", {
        "data-index": i,
        placeholder: c.notNull ? "required" : "NULL",
        autocomplete: "off",
      }))));
}

function renderExamples() {
  const numeric = state.columns.find((c) => c.type !== "string");
  const examples = ["SELECT *"];
  if (numeric) {
    examples.push(`SELECT * WHERE ${numeric.name} > 0 ORDER BY ${numeric.name} DESC`);
  }
  if (state.columns.length > 1) {
    examples.push(`SELECT ${state.columns.slice(0, 2).map((c) => c.name).join(", ")} LIMIT 5`);
  }
  $("examples").replaceChildren(...examples.map((text) =>
    el("button", {
      class: "example",
      type: "button",
      onclick: () => {
        $("query-input").value = text;
        $("query-input").focus();
      },
    }, text)));
}

async function loadRows() {
  const result = await api("POST", "/api/query", { table: state.current, command: "SELECT *" });
  if (!result.ok) {
    notify(result);
    return;
  }
  const rows = result.rows || [];
  $("row-count").textContent = `${rows.length} row${rows.length === 1 ? "" : "s"}`;
  renderGrid($("data-grid"), state.columns.map((c) => c.name), rows, { deletable: true });
}

async function refreshTable() {
  const result = await api("GET", "/api/tables/" + encodeURIComponent(state.current));
  if (result.ok) {
    state.columns = result.columns;
    renderSchema();
    renderAddRow();
    renderExamples();
  }
  await loadRows();
}

async function runQuery() {
  const command = $("query-input").value.trim();
  if (!command) return;
  const button = $("run-query");
  button.disabled = true;
  const result = await api("POST", "/api/query", { table: state.current, command });
  button.disabled = false;

  showStatus($("query-status"), result.rows && !result.message
    ? { ...result, message: `${result.rows.length} row${result.rows.length === 1 ? "" : "s"}` }
    : result);

  if (result.ok && result.rows) {
    renderGrid($("query-grid"), headersForQuery(command), result.rows);
  } else {
    $("query-grid").replaceChildren();
  }

  if (result.ok && !/^\s*SELECT\b/i.test(command)) await refreshTable();
}

async function deleteRow(key) {
  const keyColumn = state.columns[primaryKeyIndex()];
  if (!confirm(`Delete the row where ${keyColumn.name} = ${key}?`)) return;
  const result = await api("POST", "/api/query", {
    table: state.current,
    command: `DELETE WHERE ${keyColumn.name} = ${key}`,
  });
  notify(result);
  if (result.ok) await refreshTable();
}

async function addRow(event) {
  event.preventDefault();
  const inputs = [...$("add-row-fields").querySelectorAll("input")];
  const values = [];
  for (const input of inputs) {
    const column = state.columns[Number(input.dataset.index)];
    const value = input.value.trim();
    if (/[\s,]/.test(value)) {
      notify({ ok: false, message: `${column.name}: values can't contain spaces or commas.`, warnings: [] });
      input.focus();
      return;
    }
    values.push(value === "" ? "NULL" : value);
  }
  const result = await api("POST", "/api/query", {
    table: state.current,
    command: "INSERT " + values.join(","),
  });
  notify(result);
  if (result.ok) {
    for (const input of inputs) input.value = "";
    inputs[0]?.focus();
    await refreshTable();
  }
}

async function indexAction(action, column) {
  const path = `/api/tables/${encodeURIComponent(state.current)}/indexes/${encodeURIComponent(column)}`;
  let result;
  if (action === "create") result = await api("POST", path);
  else if (action === "rebuild") result = await api("POST", path + "/rebuild");
  else {
    if (!confirm(`Drop the index on ${column}?`)) return;
    result = await api("DELETE", path);
  }
  notify(result);
  await refreshTable();
}

async function deleteTable() {
  if (!confirm(`Delete the table "${state.current}" and all its data? This can't be undone.`)) return;
  const result = await api("DELETE", "/api/tables/" + encodeURIComponent(state.current));
  notify(result);
  if (result.ok) {
    state.current = null;
    state.columns = [];
    $("table-view").hidden = true;
    $("empty-state").hidden = false;
    await loadTables();
  }
}

function addColumnRow(values = {}) {
  const row = el("div", { class: "column-row" },
    el("input", { class: "col-name", placeholder: "name", autocomplete: "off", value: values.name ?? "" }),
    el("select", { class: "col-type" },
      ["int", "float", "string"].map((t) => el("option", { value: t, selected: t === values.type }, t))),
    el("input", { type: "checkbox", class: "col-pk", checked: !!values.primaryKey }),
    el("input", { type: "checkbox", class: "col-nn", checked: !!values.notNull }),
    el("button", {
      type: "button",
      class: "icon-button remove-column",
      title: "Remove this column",
      onclick: () => row.remove(),
    }, "✕"));
  const pk = row.querySelector(".col-pk");
  const nn = row.querySelector(".col-nn");
  pk.addEventListener("change", () => {
    if (pk.checked) {
      for (const other of $("new-table-columns").querySelectorAll(".col-pk")) {
        if (other !== pk) other.checked = false;
      }
      nn.checked = true;
    }
    nn.disabled = pk.checked;
  });
  nn.disabled = pk.checked;
  $("new-table-columns").append(row);
  row.querySelector(".col-name").focus();
}

function openNewTableDialog() {
  $("new-table-name").value = "";
  $("new-table-columns").replaceChildren();
  $("new-table-status").hidden = true;
  addColumnRow({ name: "id", type: "int", primaryKey: true, notNull: true });
  addColumnRow({ type: "string" });
  $("new-table-dialog").showModal();
  $("new-table-name").focus();
}

async function createTable(event) {
  event.preventDefault();
  const name = $("new-table-name").value.trim();
  const columns = [...$("new-table-columns").querySelectorAll(".column-row")].map((row) => ({
    name: row.querySelector(".col-name").value.trim(),
    type: row.querySelector(".col-type").value,
    primaryKey: row.querySelector(".col-pk").checked,
    notNull: row.querySelector(".col-nn").checked,
  }));
  const result = await api("POST", "/api/tables", { name, columns });
  if (!result.ok) {
    showStatus($("new-table-status"), result);
    return;
  }
  $("new-table-dialog").close();
  notify(result);
  await loadTables(name);
}

$("refresh-tables").addEventListener("click", () => loadTables(state.current));
$("new-table-button").addEventListener("click", openNewTableDialog);
$("add-column").addEventListener("click", () => addColumnRow({ type: "string" }));
$("cancel-new-table").addEventListener("click", () => $("new-table-dialog").close());
$("new-table-form").addEventListener("submit", createTable);
$("add-row-form").addEventListener("submit", addRow);
$("delete-table-button").addEventListener("click", deleteTable);
$("run-query").addEventListener("click", runQuery);
$("query-input").addEventListener("keydown", (event) => {
  if (event.key === "Enter" && (event.ctrlKey || event.metaKey)) {
    event.preventDefault();
    runQuery();
  }
});

loadTables();
