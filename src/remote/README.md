# src/remote

**Responsibility:** Remote control of a running Witty window over a named pipe `\.\pipe\witty-<process id>`.

**Contents:**
- `remote_request.*`: the command table and the rules for which arguments each command accepts or requires (strict: unknown commands/arguments/values are errors)
- `remote_arguments.*`: reads one `name=value` argument
- `text_escapes.*`: the backslash escapes of text arguments
- `json_text.*`: JSON string quoting and error replies
- `request_mailbox.*`: hands requests from the pipe thread to the UI thread and the reply back (5 s timeout, abandoned requests are never executed)
- `remote_client.h`, `remote_client_windows.cpp`: the client side (`send_remote_request`, `find_running_witty_processes`), used by wittyctl
- `remote_server.h`: platform-independent `RemoteServer` interface, `create_remote_server`, `remote_endpoint_name`
- `remote_server_factory_windows.cpp`: the Windows implementation choice
- `pipe_server.*`: the pipe thread (one request line and one reply line per connection, 64 KiB max)
- `socket_paths.*`: Linux socket folder (`$XDG_RUNTIME_DIR/witty`, else `/tmp/witty-<uid>`) and `witty-<pid>.sock` naming
- `unix_socket_server.*`, `remote_server_factory_posix.cpp`, `remote_client_posix.cpp`: Linux implementation (socket mode 0600, folder 0700, SO_PEERCRED user check)
- `pipe_security.*`: access rule, only the current user may open the pipe; remote clients are rejected

**Allowed dependencies:** Win32, `log`. No dependency on `app` (the executor lives in `app/remote_executor`).

**Protocol:** `<command> [pane=N] [index=N] [extent=screen|scrollback|all] [axis=right|down] [amount=N] [where=tab|right|down] [text=<rest of line>] [keys=<rest of line>]`, reply `{"ok":true,...}` or `{"ok":false,"error":"..."}`.
Commands: `list` (panes of the active tab), `ls` (all tabs with titles, panes and the split tree), `new-tab`, `show-welcome` (new tab with the welcome screen), `split-right`, `split-down`, `close-pane` (focused pane only), `select-tab index=N` (1-based), `close-tab [index=N]`, `set-title [index=N] text=...` (empty text = back to the program's title), `focus-pane pane=N` (also switches tab), `resize-pane [pane=N] axis=right|down amount=N` (N = -90..90 percent of the split, positive = wider/taller), `launch [where=tab|right|down] [cwd=C:/folder] [text=...]` (new tab or split, optionally started in a folder, then types the text and Enter; a space in `cwd` is written `%20`, the folder must exist and be a plain drive path), `send-text [pane=N] text=...` (escapes `\n \r \t \e \ \xHH`), `send-key [pane=N] keys=ctrl+c enter up f5 alt+x ...`, `get-text [pane=N] [extent=screen|scrollback|all]`.
Client: `wittyctl [--pid N] <command> ...` (see `src/ctl`).

**Known limits:** up to 8 clients at once (each on its own thread, a ninth is refused with an error reply), no authentication beyond the user-only pipe ACL, `close-pane` and `send-text` act on the active tab's panes.
