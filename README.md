# Incremental File Watcher + Parser (C)

A minimal cross-platform (Linux + Windows) system that watches a file in real time, re-reads its content on changes, and performs **incremental lexical + parsing updates** instead of rebuilding everything from scratch.

---

## 🚀 Features

- 📁 File watching (Linux: `inotify`, Windows: `ReadDirectoryChangesW`)
- ⚡ Event-driven (no polling loops)
- 🔁 Automatic re-reading of modified file
- 🧠 Incremental token diffing
- 🧩 Partial re-parsing of changed regions
- 🧮 Expression evaluation engine
- 🔄 Cross-platform architecture (Linux + Windows)

---

## 🧠 How it works

### Pipeline

```
File change event
↓
OS file watcher triggers
↓
Safe delay + retry read
↓
Read full file content
↓
Lex into tokens
↓
Diff old vs new tokens
↓
Find changed region
↓
Re-parse only affected region
↓
Replace subtree in AST
↓
Evaluate expression
```

---

## 🐧 Linux backend

Uses:

- `inotify_init`
- `inotify_add_watch`

Events handled:

- `IN_MODIFY`
- `IN_CLOSE_WRITE`
- `IN_MOVE_SELF`
- `IN_DELETE_SELF`

### Key behavior:

- Waits for file change events
- Adds small delay (`usleep`) to avoid partial writes
- Retries file reading if needed
- Re-attaches watch if file is replaced

---

## 🪟 Windows backend

Uses:

- `ReadDirectoryChangesW`

Events handled:

- `FILE_ACTION_MODIFIED`
- file rename / replacement events

### Key behavior:

- Watches directory (not file directly)
- Filters updates for target file
- Uses delay (`Sleep`) + retry loop before reading
- Handles file replacement scenarios

---

## 🧩 Incremental parsing strategy

Instead of re-parsing the full file:

- Tokens from old and new versions are compared
- A minimal changed range is computed
- Only that region is re-parsed
- AST is updated using subtree replacement

This improves performance for frequent edits.

---

## ⚙️ Build

```bash
$   chmod +x build.sh
$   ./build.sh
```
