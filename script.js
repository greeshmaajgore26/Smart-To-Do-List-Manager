
const STORAGE_KEY = "taskly-priority-tasks";

let tasks = JSON.parse(localStorage.getItem(STORAGE_KEY) || "[]");
let history = [];
let currentFilter = "all";

const form = document.getElementById("taskForm");
const titleInput = document.getElementById("taskTitle");
const priorityInput = document.getElementById("taskPriority");
const taskList = document.getElementById("taskList");
const undoBtn = document.getElementById("undoBtn");
const toast = document.getElementById("toast");

document.getElementById("today").textContent =
  new Date().toLocaleDateString(undefined, {
    weekday: "short",
    month: "short",
    day: "numeric"
  });

function saveTasks() {
  localStorage.setItem(STORAGE_KEY, JSON.stringify(tasks));
}

function rememberState() {
  history.push(JSON.stringify(tasks));

  if (history.length > 100) {
    history.shift();
  }

  undoBtn.disabled = history.length === 0;
}

function showToast(message) {
  toast.textContent = message;
  toast.classList.add("show");

  clearTimeout(showToast.timer);

  showToast.timer = setTimeout(() => {
    toast.classList.remove("show");
  }, 2200);
}

function priorityName(priority) {
  return priority === 1
    ? "High"
    : priority === 2
    ? "Medium"
    : "Low";
}

function render() {
  const total = tasks.length;
  const completed = tasks.filter(task => task.completed).length;

  document.getElementById("totalCount").textContent = total;
  document.getElementById("completedCount").textContent = completed;
  document.getElementById("pendingCount").textContent = total - completed;

  const visibleTasks = tasks
    .filter(task =>
      currentFilter === "all" ||
      (currentFilter === "pending" && !task.completed) ||
      (currentFilter === "completed" && task.completed)
    )
    .slice()
    .sort((a, b) => {
      if (a.completed !== b.completed) {
        return Number(a.completed) - Number(b.completed);
      }

      return a.priority - b.priority || b.id - a.id;
    });

  taskList.innerHTML = "";

  if (visibleTasks.length === 0) {
    taskList.innerHTML =
      '<div class="empty">No tasks here yet. Add a task to get started ✦</div>';
  } else {
    visibleTasks.forEach(task => {
      const row = document.createElement("div");
      row.className = `task-row ${task.completed ? "done" : ""}`;

      const checkbox = document.createElement("input");
      checkbox.type = "checkbox";
      checkbox.className = "task-check";
      checkbox.checked = task.completed;
      checkbox.setAttribute(
        "aria-label",
        `Mark ${task.title} completed`
      );
      checkbox.addEventListener("change", () => toggleTask(task.id));

      const info = document.createElement("div");
      info.className = "task-info";

      const name = document.createElement("div");
      name.className = "task-title";
      name.textContent = task.title;

      const meta = document.createElement("div");
      meta.className = "task-meta";
      meta.textContent = `Task #${task.id}`;

      const badge = document.createElement("span");
      badge.className =
        `priority ${priorityName(task.priority).toLowerCase()}`;
      badge.textContent = `${priorityName(task.priority)} priority`;

      meta.appendChild(badge);
      info.append(name, meta);

      const deleteButton = document.createElement("button");
      deleteButton.className = "delete-btn";
      deleteButton.type = "button";
      deleteButton.textContent = "×";
      deleteButton.setAttribute(
        "aria-label",
        `Delete ${task.title}`
      );
      deleteButton.addEventListener("click", () => deleteTask(task.id));

      row.append(checkbox, info, deleteButton);
      taskList.appendChild(row);
    });
  }

  undoBtn.disabled = history.length === 0;
}

function addTask(title, priority) {
  rememberState();

  const newId =
    tasks.reduce((max, task) => Math.max(max, task.id), 0) + 1;

  tasks.push({
    id: newId,
    title,
    priority,
    completed: false
  });

  saveTasks();
  render();
  showToast("Task added!");
}

function toggleTask(id) {
  rememberState();

  tasks = tasks.map(task =>
    task.id === id
      ? { ...task, completed: !task.completed }
      : task
  );

  saveTasks();
  render();
  showToast("Task status updated.");
}

function deleteTask(id) {
  rememberState();

  tasks = tasks.filter(task => task.id !== id);

  saveTasks();
  render();
  showToast("Task deleted. You can undo this.");
}

function undo() {
  if (history.length === 0) {
    return;
  }

  tasks = JSON.parse(history.pop());

  saveTasks();
  render();
  showToast("Last operation undone.");
}

form.addEventListener("submit", event => {
  event.preventDefault();

  const title = titleInput.value.trim();

  if (!title) {
    return;
  }

  addTask(title, Number(priorityInput.value));

  titleInput.value = "";
  priorityInput.value = "2";
  titleInput.focus();
});

document.querySelectorAll(".filter").forEach(button => {
  button.addEventListener("click", () => {
    currentFilter = button.dataset.filter;

    document.querySelectorAll(".filter").forEach(item => {
      item.classList.remove("active");
    });

    button.classList.add("active");
    render();
  });
});

undoBtn.addEventListener("click", undo);

render();
