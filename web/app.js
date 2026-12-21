// Giao diện trình duyệt. Không chứa luật nghiệp vụ: chỉ gửi yêu cầu và vẽ lại kết quả từ máy chủ C++.
"use strict";

const app = document.getElementById("app");
const dialog = document.getElementById("dialog");
const toasts = document.getElementById("toasts");

const state = {
  me: null,
  view: "",
  lastEvent: 0,      // số thứ tự sự kiện mới nhất đã nhận
  unread: 0,
  refresh: null,     // hàm tải lại màn hình hiện tại khi có sự kiện mới
};

// Mỗi tab giữ phiên riêng, nên mở hai tab để đóng vai độc giả và thủ thư cùng lúc được.
const session = {
  get: () => sessionStorage.getItem("session") || "",
  set: (token) => sessionStorage.setItem("session", token),
  clear: () => sessionStorage.removeItem("session"),
};

/* ===================== Hàm dùng chung ===================== */

// Tạo phần tử HTML. Chuỗi luôn được chèn dạng văn bản, nên tên sách có ký tự lạ cũng an toàn.
function el(tag, props = {}, ...children) {
  const node = document.createElement(tag);
  for (const [name, value] of Object.entries(props)) {
    if (value === undefined || value === false || value === null) continue;
    if (name.startsWith("on")) node.addEventListener(name.slice(2), value);
    else if (name === "class") node.className = value;
    else if (value === true) node.setAttribute(name, "");
    else node.setAttribute(name, value);
  }
  node.append(...children.flat().filter((child) => child !== null && child !== undefined && child !== false));
  return node;
}

function button(text, onclick, className = "", props = {}) {
  return el("button", { type: "button", class: className, onclick, ...props }, text);
}

function field(label, name, props = {}) {
  return el("label", {}, label, el("input", { name, autocomplete: "off", ...props }));
}

function selectField(label, name, options, onchange) {
  return el("label", {}, label,
    el("select", { name, onchange }, options.map(([value, text]) => el("option", { value }, text))));
}

function money(amount) {
  return amount.toLocaleString("vi-VN") + " đ";
}

function toast(message, kind = "") {
  // Thông điệp của Domain có nhãn kiểu "[THÀNH CÔNG]"; trên web đã phân biệt bằng màu nên bỏ nhãn.
  const text = message.replace(/\[[^\]a-z\d]+\]\s*/g, "").trim();
  if (!text) return;
  const node = el("div", { class: "toast " + kind }, text);
  toasts.append(node);
  setTimeout(() => node.remove(), 6000);
}

async function request(method, path, params = {}) {
  const body = new URLSearchParams(params);
  const options = { method, headers: { "X-Session": session.get() } };
  let url = path;
  if (method === "POST") options.body = body;
  else if ([...body].length > 0) url += "?" + body;

  let response;
  let data;
  try {
    response = await fetch(url, options);
    data = await response.json();
  } catch {
    return { ok: false, offline: true, message: "Không kết nối được máy chủ. Hãy kiểm tra Library_Web còn chạy không." };
  }
  if (response.status === 401 && state.me) {
    session.clear();
    showLogin();
    toast(data.message, "error");
    return { ok: false, message: "" };
  }
  return data;
}

// Đọc dữ liệu: chỉ báo khi lỗi. Trả về null nếu lỗi.
async function load(path, params) {
  const data = await request("GET", path, params);
  if (data.ok) return data;
  toast(data.message, "error");
  return null;
}

// Thực hiện một thao tác và luôn báo kết quả.
async function act(path, params) {
  const data = await request("POST", path, params);
  toast(data.message, data.ok ? "" : "error");
  return data.ok;
}

function formValues(form) {
  return Object.fromEntries(new FormData(form));
}

function onSubmit(handler) {
  return async (event) => {
    event.preventDefault();
    const submit = event.target.querySelector("[type=submit]");
    submit.disabled = true;
    await handler(formValues(event.target), event.target);
    submit.disabled = false;
  };
}

function openDialog(...content) {
  dialog.replaceChildren(...content);
  if (!dialog.open) dialog.showModal();
}

function closeDialog() {
  dialog.close();
}

function confirmDialog(title, text, actionText, onConfirm) {
  openDialog(
    el("h2", {}, title),
    el("p", {}, text),
    el("div", { class: "buttons" },
      button("Quay lại", closeDialog),
      button(actionText, () => { closeDialog(); onConfirm(); }, "primary")));
}

function detailList(details) {
  return el("dl", {}, details.flatMap(({ label, value }) => [el("dt", {}, label), el("dd", {}, value)]));
}

function pill(item) {
  return el("span", { class: "pill " + item.status }, item.statusText);
}

function empty(text) {
  return el("p", { class: "empty" }, text);
}

/* ===================== Đăng nhập, khung trang ===================== */

function showLogin() {
  state.me = null;
  state.refresh = null;
  if (dialog.open) dialog.close();

  let role = "reader";
  const input = el("input", { name: "id", required: true, autocomplete: "off", placeholder: "Ví dụ: ST0001" });
  const roles = [["reader", "Độc giả", "Ví dụ: ST0001"], ["librarian", "Thủ thư", "Ví dụ: LB00"]].map(([value, text, hint]) =>
    button(text, (event) => {
      role = value;
      input.placeholder = hint;
      for (const other of roles) other.setAttribute("aria-pressed", String(other === event.target));
      input.focus();
    }, "", { "aria-pressed": String(value === role) }));

  app.replaceChildren(el("div", { class: "login" },
    el("div", { class: "login-card" },
      el("h1", {}, "Thư viện Đại học"),
      el("p", { class: "muted" }, "Đăng nhập bằng mã độc giả hoặc mã thủ thư."),
      el("form", {
        onsubmit: onSubmit(async ({ id }) => {
          const data = await request("POST", "/api/login", { role, id });
          toast(data.message, data.ok ? "" : "error");
          if (!data.ok) return;
          session.set(data.token);
          await start();
        }),
      },
        el("div", { class: "segments", role: "group", "aria-label": "Vai trò" }, roles),
        el("label", {}, "Mã đăng nhập", input),
        el("button", { type: "submit", class: "primary" }, "Đăng nhập")))));
  input.focus();
}

const views = {
  reader: [
    ["borrow", "Mượn sách", borrowView],
    ["history", "Lịch sử", historyView],
    ["events", "Thông báo", eventsView],
    ["profile", "Thông tin của tôi", profileView],
  ],
  librarian: [
    ["slips", "Phiếu mượn", slipsView],
    ["counter", "Lập phiếu tại quầy", counterView],
    ["readers", "Độc giả", readersView],
    ["books", "Kho sách", booksView],
    ["report", "Báo cáo", reportView],
    ["events", "Thông báo", eventsView],
    ["profile", "Thông tin của tôi", profileView],
  ],
};

async function start() {
  const me = await request("GET", "/api/me");
  if (!me.ok) {
    if (!me.offline) session.clear();
    showLogin();
    if (me.offline) toast(me.message, "error");
    return;
  }
  const events = await request("GET", "/api/events");
  state.me = me;
  state.lastEvent = events.ok ? events.last : 0;
  state.unread = 0;
  document.title = me.name + " · Thư viện";

  app.replaceChildren(
    el("header", { class: "top" },
      el("div", { class: "top-inner" },
        el("div", { class: "title" }, me.library),
        el("div", { class: "who" }, el("strong", {}, me.name),
          (me.role === "reader" ? "Độc giả " : "Thủ thư ") + me.id),
        button("Đăng xuất", logout))),
    el("nav", { "aria-label": "Chức năng" }, el("div", { class: "nav-inner" })),
    el("main"));
  showView(views[me.role][0][0]);
}

function drawNav() {
  const nav = app.querySelector(".nav-inner");
  if (!nav) return;
  nav.replaceChildren(...views[state.me.role].map(([id, title]) =>
    button([title, id === "events" && state.unread > 0 && el("span", { class: "badge" }, String(state.unread))],
      () => showView(id), "", { "aria-current": id === state.view ? "page" : undefined })));
}

function showView(id) {
  state.view = id;
  state.refresh = null;
  if (id === "events") state.unread = 0;
  drawNav();
  const main = app.querySelector("main");
  const page = el("div", { class: "page" });
  main.replaceChildren(page);
  views[state.me.role].find(([viewId]) => viewId === id)[2](page);
}

async function logout() {
  const data = await request("GET", "/api/cart");
  const leave = async () => {
    await act("/api/logout");
    session.clear();
    showLogin();
  };
  const count = data.ok && data.cart ? data.cart.books.length : 0;
  if (count === 0) return leave();
  confirmDialog("Đăng xuất?", `Giỏ sách còn ${count} cuốn chưa gửi. Đăng xuất sẽ hủy giỏ và trả sách lại kệ.`,
    "Đăng xuất", leave);
}

/* ===================== Tìm sách và giỏ sách (dùng chung cho độc giả và quầy) ===================== */

async function showBook(id) {
  const data = await load("/api/book", { id });
  if (!data) return;
  openDialog(
    el("h2", {}, data.book.name),
    detailList(data.details),
    el("div", { class: "buttons" }, button("Đóng", closeDialog)));
}

function bookBody(book) {
  return el("div", { class: "body" },
    button(book.name, () => showBook(book.id), "link"),
    el("div", { class: "small muted" }, `${book.author} · ${book.location}`));
}

// Ô tìm kiếm + danh sách có phân trang. actionsFor(book) trả về các nút của từng cuốn.
function bookFinder(title, actionsFor) {
  const list = el("ul", { class: "items" });
  const count = el("span", { class: "muted small" });
  const pager = el("div", { class: "pager" });
  let keyword = "";
  let page = 1;
  let latest = 0;

  async function reload() {
    const ticket = ++latest;
    const data = await load("/api/books", { q: keyword, page });
    if (!data || ticket !== latest) return;   // bỏ kết quả của lần tìm cũ về trễ
    page = data.page;
    count.textContent = `${data.total.toLocaleString("vi-VN")} cuốn`;
    list.replaceChildren(...data.books.map((book) => el("li", {},
      el("span", { class: "code" }, book.id), bookBody(book), pill(book),
      el("div", { class: "actions" }, actionsFor(book)))));
    if (data.total === 0) list.replaceChildren(empty("Không tìm thấy tài liệu phù hợp. Hãy thử từ khóa ngắn hơn."));
    const go = (step) => () => { page += step; reload(); };
    pager.replaceChildren(...(data.pages > 1 ? [
      button("Trang trước", go(-1), "", { disabled: page <= 1 }),
      el("span", {}, `${page} / ${data.pages}`),
      button("Trang sau", go(1), "", { disabled: page >= data.pages })] : []));
  }

  const panel = el("section", { class: "panel" },
    el("div", { class: "panel-head" }, el("h2", {}, title), count),
    el("form", {
      class: "row", role: "search",
      onsubmit: onSubmit(async ({ q }) => { keyword = q; page = 1; await reload(); }),
    },
      el("div", { class: "grow" }, field("Tên sách, tác giả, mã sách, môn học, chuyên ngành...", "q", { type: "search" })),
      el("button", { type: "submit", class: "primary" }, "Tìm sách")),
    list, pager);
  return { panel, reload };
}

function borrowingDesk(root, options) {
  const cartPanel = el("section", { class: "panel cart" });
  let inCart = new Set();

  const finder = bookFinder("Tìm sách", (book) => [
    inCart.has(book.id)
      ? button("Trong giỏ", null, "", { disabled: true })
      : button("Thêm vào giỏ", () => change("/api/cart/add", { id: book.id })),
  ]);

  async function change(path, params) {
    await act(path, params);
    await reload();
  }

  async function reload() {
    const data = await load("/api/cart");
    if (!data) return;
    if (!data.cart) {
      state.refresh = null;   // đang chờ nhập mã độc giả, đừng vẽ lại ô nhập
      return options.onClosed();
    }
    drawCart(data.cart);
    await finder.reload();
  }

  function drawCart(cart) {
    inCart = new Set(cart.books.map((book) => book.id));
    const hasBooks = cart.books.length > 0;
    cartPanel.replaceChildren(
      el("div", { class: "panel-head" }, el("h2", {}, options.title(cart)),
        el("span", { class: "muted small" }, `còn mượn được ${cart.remaining}`)),
      hasBooks
        ? el("ul", { class: "items" }, cart.books.map((book) => el("li", {},
            el("div", { class: "body" }, el("span", { class: "code" }, book.id), el("br"),
              button(book.name, () => showBook(book.id), "link")),
            button("Bỏ", () => change("/api/cart/remove", { id: book.id }), "danger"))))
        : empty("Giỏ đang trống. Tìm sách rồi bấm Thêm vào giỏ."),
      el("div", { class: "actions" },
        button("Hoàn tác", () => change("/api/cart/undo"), "", { disabled: !cart.canUndo }),
        button("Làm trống", () => change("/api/cart/clear"), "", { disabled: !hasBooks }),
        options.actions({ hasBooks, change })));
  }

  root.append(el("div", { class: "columns" }, finder.panel, cartPanel));
  state.refresh = reload;
  reload();
}

function borrowView(root) {
  borrowingDesk(root, {
    title: (cart) => `Giỏ sách (${cart.books.length})`,
    actions: ({ hasBooks, change }) => [
      button("Gửi phiếu mượn", () => change("/api/cart/send"), "primary", { disabled: !hasBooks }),
    ],
    onClosed: () => {},
  });
}

function counterView(root) {
  const showStart = () => root.replaceChildren(el("section", { class: "panel" },
    el("h2", {}, "Lập phiếu tại quầy"),
    el("p", { class: "muted" }, "Nhập mã độc giả để mở phiếu. Khi hoàn tất, sách được giao ngay cho độc giả."),
    el("form", {
      class: "row",
      onsubmit: onSubmit(async ({ id }) => { if (await act("/api/counter/start", { id })) showDesk(); }),
    },
      el("div", { class: "grow" }, field("Mã độc giả", "id", { required: true, placeholder: "ST0001" })),
      el("button", { type: "submit", class: "primary" }, "Mở phiếu"))));

  const showDesk = () => {
    root.replaceChildren();
    borrowingDesk(root, {
      title: (cart) => `Phiếu của ${cart.readerName} (${cart.readerId})`,
      actions: ({ hasBooks, change }) => [
        button("Hoàn tất và giao sách", () => change("/api/counter/finish"), "primary", { disabled: !hasBooks }),
        button("Hủy phiếu này", () => change("/api/counter/cancel"), "danger"),
      ],
      onClosed: showStart,
    });
  };
  showDesk();   // nếu chưa mở phiếu nào, onClosed sẽ hiện ô nhập mã độc giả
}

/* ===================== Phiếu mượn ===================== */

function slipCard(slip, actions = [], showReader = true) {
  const facts = [
    showReader && `${slip.readerName} (${slip.readerId})`,
    slip.borrowDate && `Mượn ${slip.borrowDate}`,
    slip.dueDate && `Hạn trả ${slip.dueDate}`,
    slip.returnDate && `Đã trả ${slip.returnDate}`,
    slip.approver && `Thủ thư ${slip.approver}`,
  ].filter(Boolean).join(" · ");
  return el("article", { class: "slip" },
    el("div", { class: "panel-head" }, el("h3", {}, "Phiếu ", el("span", { class: "code" }, slip.id)), pill(slip)),
    el("p", { class: "small muted" }, facts),
    el("ul", { class: "books" }, slip.books.map((book) =>
      el("li", {}, el("span", { class: "code" }, book.id), " ", book.name))),
    slip.fine > 0 && el("p", { class: "debt" }, "Tiền phạt: " + money(slip.fine)),
    actions.length > 0 && el("div", { class: "actions" }, actions));
}

function historyView(root) {
  const list = el("div");
  async function reload(limit) {
    const data = await load("/api/history", { limit });
    if (!data) return;
    list.replaceChildren(...data.slips.map((slip) => slipCard(slip, [], false)));
    if (data.slips.length === 0) list.replaceChildren(empty("Bạn chưa có phiếu mượn nào."));
  }
  const select = selectField("Số phiếu gần nhất", "limit", [["5", "5"], ["10", "10"], ["50", "50"]],
    (event) => reload(event.target.value));
  root.append(el("section", { class: "panel" },
    el("div", { class: "panel-head" }, el("h2", {}, "Lịch sử mượn sách"), select), list));
  state.refresh = () => reload(select.querySelector("select").value);
  state.refresh();
}

function slipsView(root) {
  const list = el("div");
  let status = "WaitingForPickup";
  let reader = "";

  async function reload() {
    const wanted = status;
    const data = await load("/api/slips", { status, reader });
    if (!data || wanted !== status) return;
    list.replaceChildren(...data.slips.map((slip) => slipCard(slip, slipActions(slip))));
    if (data.slips.length === 0) {
      list.replaceChildren(empty(status === "WaitingForPickup" ? "Không có phiếu nào đang chờ nhận sách."
                                                               : "Không có phiếu nào ở trạng thái này."));
    }
  }

  const run = async (path, params) => { await act(path, params); await reload(); };

  function slipActions(slip) {
    if (slip.status === "WaitingForPickup") {
      return [
        button("Bàn giao sách", () => run("/api/slip/handover", { id: slip.id }), "primary"),
        button("Hủy phiếu", () => confirmDialog("Hủy phiếu?", `Phiếu ${slip.id} sẽ bị hủy và sách được trả lại kệ.`,
          "Hủy phiếu", () => run("/api/slip/cancel", { id: slip.id })), "danger"),
      ];
    }
    if (slip.status === "Borrowing") return [button("Nhận trả sách", () => returnDialog(slip), "primary")];
    return [];
  }

  function returnDialog(slip) {
    openDialog(
      el("h2", {}, "Nhận trả phiếu " + slip.id),
      el("p", { class: "muted" }, "Chọn tình trạng từng cuốn. Tiền phạt do hệ thống tự tính."),
      el("form", {
        onsubmit: onSubmit(async (values) => {
          const conditions = slip.books.map((book) => values[book.id]).join(",");
          closeDialog();
          await run("/api/slip/return", { id: slip.id, conditions });
        }),
      },
        slip.books.map((book) => selectField(`${book.id} · ${book.name}`, book.id,
          [["Available", "Bình thường"], ["Damaged", "Hư hỏng"], ["Lost", "Mất sách"]])),
        el("div", { class: "buttons" }, button("Quay lại", closeDialog),
          el("button", { type: "submit", class: "primary" }, "Xác nhận trả sách"))));
  }

  const tabs = [["WaitingForPickup", "Chờ nhận"], ["Borrowing", "Đang mượn"], ["Returned", "Đã trả"], ["Cancelled", "Đã hủy"]]
    .map(([value, text]) => button(text, (event) => {
      status = value;
      for (const tab of tabs) tab.setAttribute("aria-pressed", String(tab === event.target));
      reload();
    }, "", { "aria-pressed": String(value === status) }));

  root.append(el("section", { class: "panel" },
    el("div", { class: "panel-head" }, el("h2", {}, "Phiếu mượn"),
      el("div", { class: "segments", role: "group", "aria-label": "Trạng thái phiếu" }, tabs)),
    el("form", { class: "row", onsubmit: onSubmit(async (values) => { reader = values.reader; await reload(); }) },
      el("div", { class: "grow" }, field("Lọc theo mã độc giả (để trống để xem tất cả)", "reader", { placeholder: "ST0001" })),
      el("button", { type: "submit" }, "Lọc")),
    list));
  state.refresh = reload;
  reload();
}

/* ===================== Độc giả ===================== */

function tabbedPanel(root, tabs) {
  const content = el("div", { class: "stack" });
  const show = (index) => {
    buttons.forEach((item, i) => item.setAttribute("aria-pressed", String(i === index)));
    content.replaceChildren();
    tabs[index][1](content);
  };
  const buttons = tabs.map(([title], index) => button(title, () => show(index)));
  root.append(el("div", { class: "segments", role: "group" }, buttons), content);
  show(0);
}

function table(headers, rows) {
  return el("div", { class: "table-wrap" }, el("table", {},
    el("thead", {}, el("tr", {}, headers.map((text) => el("th", { class: text.startsWith("#") ? "number" : "" }, text.replace("#", ""))))),
    el("tbody", {}, rows)));
}

function code(text) {
  return el("span", { class: "code" }, text);
}

function readersView(root) {
  const panel = el("section", { class: "panel" }, el("h2", {}, "Quản lý độc giả"));
  root.append(panel);
  tabbedPanel(panel, [
    ["Danh sách", readerList],
    ["Thêm độc giả", readerForm],
    ["Quá hạn", overdueList],
    ["Còn nợ phạt", debtorList],
  ]);
}

function readerRow(reader, reload) {
  return el("tr", {},
    el("td", {}, code(reader.id)),
    el("td", {}, button(reader.name, () => readerDialog(reader.id, reload), "link")),
    el("td", {}, reader.phone),
    el("td", { class: "number" }, `${reader.borrowed} / ${reader.maxBorrow}`),
    el("td", { class: "number" + (reader.debt > 0 ? " debt" : "") }, money(reader.debt)));
}

const readerHeaders = ["Mã", "Họ tên", "Điện thoại", "#Đang mượn", "#Nợ phạt"];

async function readerList(root) {
  const holder = el("div");
  let readers = [];
  let filter = "";
  const draw = () => {
    const key = filter.trim().toLocaleLowerCase("vi");
    const found = readers.filter((reader) => (reader.id + " " + reader.name).toLocaleLowerCase("vi").includes(key));
    holder.replaceChildren(found.length > 0 ? table(readerHeaders, found.map((reader) => readerRow(reader, reload)))
                                            : empty("Không tìm thấy độc giả phù hợp."));
  };
  const reload = async () => {
    const data = await load("/api/readers");
    if (!data) return;
    readers = data.readers;
    draw();
  };
  root.append(el("div", { class: "stack" },
    field("Tìm theo mã hoặc tên", "filter", { type: "search", oninput: (event) => { filter = event.target.value; draw(); } }),
    holder));
  await reload();
}

async function readerDialog(id, onChange) {
  const data = await load("/api/reader", { id });
  if (!data) return;
  const reader = data.reader;
  const run = async (path, params) => {
    if (!await act(path, params)) return;
    closeDialog();
    onChange();
  };
  openDialog(
    el("h2", {}, reader.name),
    detailList(data.details),
    reader.debt > 0 && el("form", { class: "row", onsubmit: onSubmit(({ amount }) => run("/api/penalty", { id, amount })) },
      el("div", { class: "grow" }, field("Thu tiền phạt (đồng)", "amount", { required: true, inputmode: "numeric", value: reader.debt })),
      el("button", { type: "submit", class: "primary" }, "Thu phạt")),
    el("form", { class: "row", onsubmit: onSubmit(({ phone }) => run("/api/reader/phone", { id, phone })) },
      el("div", { class: "grow" }, field("Số điện thoại mới (10 chữ số)", "phone", { required: true, inputmode: "numeric", value: reader.phone })),
      el("button", { type: "submit" }, "Đổi số")),
    el("div", { class: "buttons" },
      button("Xóa độc giả", () => confirmDialog("Xóa độc giả?",
        `Xóa ${reader.name} (${id}) cùng toàn bộ lịch sử phiếu. Không khôi phục lại được.`,
        "Xóa độc giả", () => run("/api/reader/remove", { id })), "danger"),
      button("Đóng", closeDialog)));
}

function readerForm(root) {
  const unit = field("Chuyên ngành", "unit", { required: true });
  root.append(el("form", {
    onsubmit: onSubmit(async (values, form) => { if (await act("/api/reader/add", values)) form.reset(); }),
  },
    el("div", { class: "form-grid" },
      selectField("Loại độc giả", "type", [["ST", "Sinh viên"], ["LT", "Giảng viên"]], (event) => {
        unit.firstChild.textContent = event.target.value === "ST" ? "Chuyên ngành" : "Khoa / viện công tác";
      }),
      field("Mã (ST hoặc LT và số)", "id", { required: true, placeholder: "ST0999" }),
      field("Họ tên", "name", { required: true }),
      field("Số điện thoại (10 chữ số)", "phone", { required: true, inputmode: "numeric" }),
      unit),
    el("p", { class: "form-end" }, el("button", { type: "submit", class: "primary" }, "Thêm độc giả"))));
}

async function overdueList(root) {
  const data = await load("/api/overdue");
  if (!data) return;
  root.append(data.overdue.length === 0 ? empty("Không có phiếu mượn quá hạn nào.")
    : table(["Phiếu", "Độc giả", "Hạn trả", "#Quá hạn"], data.overdue.map(({ slip, days }) => el("tr", {},
        el("td", {}, code(slip.id)),
        el("td", {}, `${slip.readerName} (${slip.readerId})`),
        el("td", {}, slip.dueDate),
        el("td", { class: "number debt" }, `${days} ngày`)))));
}

async function debtorList(root) {
  const data = await load("/api/debtors");
  if (!data) return;
  const reload = () => { root.replaceChildren(); debtorList(root); };
  root.append(data.readers.length === 0 ? empty("Không có độc giả nào đang nợ tiền phạt.")
    : table(readerHeaders, data.readers.map((reader) => readerRow(reader, reload))));
}

/* ===================== Kho sách ===================== */

function booksView(root) {
  const stats = el("div", { class: "stats" });
  const reloadStats = async () => {
    const data = await load("/api/stats");
    if (!data) return;
    const cell = (label, value) => el("div", {}, el("strong", {}, value.toLocaleString("vi-VN")), label);
    stats.replaceChildren(cell("Tổng số", data.total), cell("Trên kệ", data.available), cell("Đặt trước", data.reserved),
      cell("Đang mượn", data.borrowed), cell("Hỏng", data.damaged), cell("Mất", data.lost));
  };
  const panel = el("section", { class: "panel" }, el("h2", {}, "Quản lý kho sách"), stats);
  root.append(panel);
  tabbedPanel(panel, [
    ["Tất cả sách", (content) => {
      const finder = bookFinder("Tra cứu", (book) => [
        button("Sửa", () => bookDialog(book, () => { finder.reload(); reloadStats(); })),
      ]);
      finder.panel.className = "finder";
      content.append(finder.panel);
      finder.reload();
    }],
    ["Đang được mượn", borrowedList],
    ["Thêm sách", (content) => bookForm(content, reloadStats)],
  ]);
  state.refresh = reloadStats;
  reloadStats();
}

function bookDialog(book, onChange) {
  const run = async (path, params) => {
    if (!await act(path, { id: book.id, ...params })) return;
    closeDialog();
    onChange();
  };
  openDialog(
    el("h2", {}, book.name),
    el("p", { class: "muted" }, code(book.id), ` · ${book.author} · `, pill(book)),
    el("form", { class: "row", onsubmit: onSubmit(({ location }) => run("/api/book/location", { location })) },
      el("div", { class: "grow" }, field("Vị trí kệ", "location", { required: true, value: book.location })),
      el("button", { type: "submit" }, "Đổi vị trí")),
    el("form", { class: "row", onsubmit: onSubmit(({ status }) => run("/api/book/status", { status })) },
      el("div", { class: "grow" }, selectField("Trạng thái mới", "status",
        [["Available", "Còn trên kệ"], ["Damaged", "Bị hỏng"], ["Lost", "Bị mất"]])),
      el("button", { type: "submit" }, "Đổi trạng thái")),
    el("div", { class: "buttons" },
      button("Xóa sách", () => confirmDialog("Xóa sách?", `Xóa [${book.id}] ${book.name} khỏi kho. Không khôi phục lại được.`,
        "Xóa sách", () => run("/api/book/remove")), "danger"),
      button("Đóng", closeDialog)));
}

async function borrowedList(root) {
  const data = await load("/api/borrowed");
  if (!data) return;
  root.append(data.rows.length === 0 ? empty("Hiện không có sách nào đang được mượn.")
    : table(["Mã", "Tên sách", "Người mượn", "Hạn trả"], data.rows.map((row) => el("tr", {},
        el("td", {}, code(row.book.id)),
        el("td", {}, row.book.name),
        el("td", {}, `${row.readerName} (${row.readerId})`),
        el("td", {}, row.dueDate)))));
}

function bookForm(root, onAdded) {
  const extra = el("div", { class: "form-grid" });
  const drawExtra = (type) => extra.replaceChildren(...{
    TB: () => [field("Môn học", "topic", { required: true })],
    RB: () => [field("Lĩnh vực nghiên cứu", "topic", { required: true }),
               selectField("Sách độc bản", "unique", [["0", "Không, cho mượn về"], ["1", "Có, chỉ đọc tại chỗ"]])],
    TH: () => [field("Chuyên ngành", "topic", { required: true }),
               field("Giảng viên hướng dẫn", "advisor", { required: true }),
               selectField("Bậc đào tạo", "degree", [["Kỹ sư", "Kỹ sư"], ["Thạc sĩ", "Thạc sĩ"], ["Tiến sĩ", "Tiến sĩ"]])],
  }[type]());

  root.append(el("form", {
    onsubmit: onSubmit(async (values, form) => {
      const [year, month, day] = values.published.split("-");
      if (!await act("/api/book/add", { ...values, published: `${day}/${month}/${year}` })) return;
      form.reset();
      drawExtra("TB");
      onAdded();
    }),
  },
    el("div", { class: "form-grid" },
      selectField("Loại sách", "type", [["TB", "Giáo trình (TB)"], ["RB", "Sách tham khảo (RB)"], ["TH", "Luận văn (TH)"]],
        (event) => drawExtra(event.target.value)),
      field("Mã (TB, RB hoặc TH và số)", "id", { required: true, placeholder: "TB9999" }),
      field("Tên sách", "name", { required: true }),
      field("Tác giả", "author", { required: true }),
      field("Ngày xuất bản", "published", { type: "date", required: true }),
      field("Vị trí kệ", "location", { required: true, placeholder: "Kệ A01" })),
    extra,
    el("p", { class: "form-end" }, el("button", { type: "submit", class: "primary" }, "Thêm sách"))));
  drawExtra("TB");
}

/* ===================== Báo cáo, thông báo, thông tin ===================== */

function reportView(root) {
  const result = el("div", { class: "stack" });
  async function show(format) {
    const data = await load("/api/report", { format });
    if (!data) return;
    const save = () => {
      const url = URL.createObjectURL(new Blob([data.content], { type: "text/plain;charset=utf-8" }));
      el("a", { href: url, download: data.fileName }).click();
      setTimeout(() => URL.revokeObjectURL(url), 1000);
    };
    result.replaceChildren(
      el("div", { class: "panel-head" }, el("h3", {}, data.fileName), button("Tải file về", save, "primary")),
      el("pre", {}, data.content));
  }
  root.append(el("section", { class: "panel" },
    el("h2", {}, "Báo cáo vận hành"),
    el("p", { class: "muted" }, "Gồm tình trạng kho, phiếu quá hạn và độc giả còn nợ phạt. Xuất báo cáo không làm thay đổi dữ liệu."),
    el("div", { class: "row" }, button("Văn bản (.txt)", () => show("txt")), button("CSV (.csv)", () => show("csv")),
      button("Markdown (.md)", () => show("md"))),
    result));
}

function describeEvent(event) {
  const amount = event.amount > 0 ? ` ${money(event.amount)}` : "";
  switch (event.type) {
    case "SLIP_SUBMITTED": return `Phiếu ${event.reference} vừa được gửi, đang chờ nhận sách.`;
    case "SLIP_HANDED_OVER": return `Phiếu ${event.reference} đã được bàn giao sách.`;
    case "SLIP_RETURNED": return `Phiếu ${event.reference} đã trả sách.` + (amount && ` Tiền phạt${amount}.`);
    case "PENALTY_COLLECTED": return `Đã thu${amount} tiền phạt.`;
    case "SLIP_CANCELLED": return `Phiếu ${event.reference} đã bị hủy.`;
    default: return event.type;
  }
}

function eventsView(root) {
  const list = el("div");
  root.append(el("section", { class: "panel" },
    el("h2", {}, "Thông báo"),
    el("p", { class: "muted" }, "Các sự kiện từ lúc máy chủ khởi động, mới nhất ở trên."), list));
  state.refresh = async () => {
    const data = await load("/api/events");
    if (!data) return;
    list.replaceChildren(data.events.length === 0 ? empty("Chưa có thông báo nào.")
      : table(["Ngày", "Sự kiện", "Độc giả", "Nội dung"], data.events.reverse().map((event) => el("tr", {},
          el("td", {}, event.date), el("td", {}, code(event.type)),
          el("td", {}, code(event.readerId)), el("td", {}, describeEvent(event))))));
  };
  state.refresh();
}

async function profileView(root) {
  const me = await load("/api/me");
  if (!me) return;
  root.append(el("section", { class: "panel" },
    el("h2", {}, me.name), detailList(me.details), el("p", { class: "small muted" }, "Hôm nay: " + me.today)));
}

// Kênh thông báo YC3: hỏi máy chủ vài giây một lần, đồng thời giữ phiên đăng nhập còn sống.
async function pollEvents() {
  if (state.me) {
    const current = state.me;
    const data = await request("GET", "/api/events", { after: state.lastEvent });
    if (data.ok && state.me === current) {
      state.lastEvent = data.last;
      if (data.events.length > 0) {
        // Việc do chính mình vừa làm đã có thông báo kết quả, chỉ báo thêm việc do người khác làm.
        // Phiếu lập tại quầy vừa gửi đã giao ngay, nên không báo là đang chờ.
        const handedOver = new Set(data.events.filter((event) => event.type === "SLIP_HANDED_OVER")
          .map((event) => event.reference));
        const fromOthers = data.events.filter((event) => state.me.role === "librarian"
          ? event.type === "SLIP_SUBMITTED" && !handedOver.has(event.reference)
          : event.type !== "SLIP_SUBMITTED");
        for (const event of fromOthers) toast(describeEvent(event), "event");
        if (state.view !== "events") state.unread += fromOthers.length;
        drawNav();
        if (state.refresh) state.refresh();
      }
    }
  }
  setTimeout(pollEvents, 3000);
}

dialog.addEventListener("click", (event) => {
  if (event.target === dialog) closeDialog();   // bấm ra ngoài để đóng
});

if (session.get()) start();
else showLogin();
pollEvents();
