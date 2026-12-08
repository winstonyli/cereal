---
status: active
---
# Answers in the client's text: plan (k1)

Spec: `docs/CLIENT_TEXT_DESIGN.md` (decisions 1-6, 2026-12-08). Executed inline; one review of the branch at the end.

## Global constraints

- Behavior is the spec's: decisions 1-6 (section 7), the touch rule and refusals (sections 4, 5). The wait stays
  1.5 s; `pos_damaged` and the notifications are unchanged.
- C style of `src/`: C99, 4-space indent, `/* */` comments in the file's voice, `VEC`, `xmalloc`/`xcalloc`, `Arena`;
  statics for file-local helpers; one header comment per exported function in the `.h`.
- `tests/run.sh` stays POSIX sh (`dash -n` passes in `j_posix`; no `local`, no arrays); every `j_*` it defines has a
  `row` (the l1 guard).
- Checks run in WSL in `~/cereal-s1` after `sh ~/cereal-s1/.sync.sh`. A single LSP session:
  `python3 tests/lsp_session.py ./cereal tests/lsp/NAME.json` (and again with
  `--flags "-fparallel=on -fparallel-chunk=1 -fparallel-threads=3"`), exit 0 on a match, `--update` rewrites
  `.expected`. The suite (`sh tests/run.sh`, minutes) goes through `run.ps1 -Kind gate` with a watcher (RUNS.md).
- Commits end with the attribution line; never push or tag.

## Tasks

T1-T2 change no transcript: `PqFiles` keeps loading the snapshot's text first until T3, so a request's snapshot maps
are the identity. Three exceptions, all only while a text is behind another: T1's rule moves a project entry that
starts exactly at a pure insertion past it (`through` kept it before); T1 drops B5 10.3's first row (a record
whose hash is the snapshot's but not the disk's now fails `pq_disk_is` and hints the sweep), and workspace/symbol, which has no snapshot
`SrcMgr`: from T2 its open-unit candidates are placed from their unit's `SrcFile` into the document's text, which
differs only while a build is behind the document (`wsym.json` holds checks, not builds; its transcript is the check).
T3 flips `cur` to the client's text and lands the behavior tests.

### T1 The rule, sources and one `PqFiles` per run (`csymidx.c`, `projq.c`, `server.c`, `features.c`), selftest `pqmap`

- `csymidx.c`/`.h`, beside `cindex_edit_map` (which stays for the carry paths):
  `bool cindex_edit_place(const CIdxEdit *e, uint32_t off, uint32_t len, bool end, uint32_t *out);`
  the rule of spec 3: `len > 0` maps iff `off + len <= pre` or `off >= old_end`; a point maps unless
  `pre < p < old_end`; at `pre == old_end` a point moves to `new_end` unless `end` (an extent's end stays before);
  failing, `*out = pre`. Written over `cindex_edit_map` (the failure test plus the one `!end && pre == old_end` case),
  not as a second copy of its arithmetic; identical texts need no branch (`pre == old_end == new_end`).
- `projq.h`/`.c` (spec decisions 3, 4): `PqFile` deletes `disk`, `disklen`, `diskhash`, `fwd`, `rev`, `disk_loaded`,
  `fwd_done`, `rev_done` and gets two edits, one per source kind:
  `struct { char *text; size_t len; uint64_t hash; CIdxEdit edit; bool tried, edit_done; } disk;` and
  `struct { const SrcFile *sf; CIdxEdit edit; } snap;` (`snap.edit` is recomputed when another `SrcFile` is named:
  workspace/symbol places candidates of several units). For a file that is not open, `cur` is the disk's text, so
  `disk` takes `cur`'s text and hash and `same` (no second read); it is read separately only for an open file.
  `lsp_doc_state` (server.c:754) hashes the whole text, mark included (spec 3; its comment goes). Static `through` and the reverse `cindex_text_edit` call go: the back edit is the forward one with
  `old_end`/`new_end` swapped.
- A source is a `const SrcFile *` (a snapshot's buffer) or NULL (the disk: one lazy read). Exported:
  `bool pq_place(PqFiles *fs, PqFile *f, const SrcFile *from, uint32_t off, uint32_t len, bool end, uint32_t *out);`
  `bool pq_unplace(PqFiles *fs, PqFile *f, const SrcFile *to, uint32_t off, uint32_t len, bool end, uint32_t *out, bool *touch);`
  (`end` applies to a point, `len == 0`: an extent's end, which stays before a pure insertion; `touch`, may be NULL, is
  set when `pre <= off <= new_end` and the texts differ). An extent is two calls, the second with `end`, then
  `ob <= oe` is clamped by the caller (one that contains the whole span still maps).
  `bool pq_disk_is(PqFiles *fs, PqFile *f, uint64_t fhash);` (the record's text is the disk's; false sets `fs->hint`):
  every project-record caller (`projq.c`'s `pq_place` calls at 395, 436, 475-477, 545, 673, and workspace/symbol's
  at features.c:1228) asks it, then places from NULL. B5 10.3's first row goes (the spec, section 3).
  `bool pq_hash(PqFiles *fs, PqFile *f, uint64_t *out);` (`cur`'s; false: no client text);
  `void pq_linecol(PqFiles *fs, PqFile *f, size_t off, uint32_t *line, uint32_t *ch);` (the static `pos_of`,
  exported: folding, semantic tokens and line-only answers need it).
  A file with no disk text (untitled, deleted) fails from NULL, and to NULL is the identity, as the old static
  `pq_unplace` did: the project holds no records of a file not on disk, so `pq_key`'s anchor matches none and the key
  still names the open unit's decl (test (d)). A caller never passes an unchecked `cindex_srcfile` result as a
  source: NULL there means the snapshot lacks the file; a list skips the entry, and `pq_key` keeps its contract
  (projq.h:89): it always fills `*out` (the unit's own anchor) and returns false, meaning the project has nothing
  under the key (`c_sym` keeps the entry, features.c:2096; `rename_plan` refuses, 1703). An extent end strictly inside the span fails
  like its start; a pure-insertion extent `[pre, pre)` needs only `oe >= ob`.
- `pq_key` (the only current caller of the old static `pq_unplace`) calls the new one in T1 with `to` NULL; its
  snapshot-anchored body is T2.
- `pq_init` keeps its `SrcMgr *sm` parameter and `load`'s snapshot-first branch until T3 replaces both (today's code,
  not a new stopgap).
- `int pq_selftest(void);` in `projq.c`, `{"pqmap", pq_selftest}` in `main.c`'s table (`#include "lsp/projq.h"`),
  `pqmap` in `j_selftest`'s loop (`tests/run.sh`). Its `SrcFile`s are stack ones with `buf`, `size` only.
- Tests first (`pq_selftest`, each a failing `fprintf` + return 1): (a) every point and every 1- and 2-byte range
  strictly outside `[pre, max(old_end, new_end)]`, over a table of text pairs (insertion, deletion, replacement, pure
  insertion at 0 and at the end, identical texts, an identifier grown across the boundary), placed then unplaced, is
  the identity (this also pins the swapped back edit); (b) the boundaries, as separate asserted cases on a table row
  with a span of at least 2 bytes: range ending at `pre` maps, ending at `pre + 1` fails; range starting at `old_end`
  maps, at `old_end - 1` fails; point at `pre` and at `old_end` maps, at `pre + 1` fails with `*out == pre`; at a pure
  insertion a point goes to `new_end`, an extent's end (`end`) stays at `pre`, and the extent `[pre, pre)` placed as two
  points gives `oe >= ob` after the clamp; for a deletion (`new_end == pre`) a point at `pre` places to `pre` and unplaces to `old_end` (not the
  identity: pinned); `pq_unplace`'s `touch` is true at `pre` and `new_end`, false at `pre - 1` (rows with `pre > 0`) and `new_end + 1`;
  (c) a path with no file and a `doc_text` stub returning NULL: `pq_place` and `pq_unplace` fail; (d) an open
  document with no disk file: `pq_unplace` to NULL is the identity, `pq_place` from NULL fails; (e) `pq_disk_is` is true for the disk's hash only;
  (f) two `SrcFile`s of one path with different texts, named alternately: each places through its own edit.
- One `PqFiles` per run (`server.c`, `features.c`): `handle_request` and `deferred_run` call `pq_init(&fs,
  &r.snap->tu.sm, r.doc_text, r.enc)` after `r.snap` and `r.arena` are set and before `begin_response`.
  `lsp_workspace_symbols` and `pq_selftest` pass NULL.
- `lsp.h` `Req`: add `struct PqFiles *pq;` (in). (`uri_file`/`uri` stay until T2 removes `json_location`.)
- `handle_request`: a `PqFiles` on its stack, `pq_init` after the `!r.snap` exit (so that exit needs no free),
  `r.pq = &fs`; `pq_free` on every later exit (the rename error branch, the normal end; the `!r.file` case writes
  `json_null` and falls through to the normal end) and before deferral, which sets `q->r.pq = NULL`. `deferred_run`
  makes and frees its own around `lsp_rename`/`lsp_code_action`.
- `features.c`: `goto_entity`, `lsp_type_definition`, `lsp_references`, `lsp_prepare_call_hierarchy`, `lsp_calls`
  and `rename_plan` use `r->pq`; their `pq_init`/`pq_free` go. `RenPlan.fs` becomes `PqFiles *fs` (borrowed);
  `ren_plan_free` stops freeing it. `lsp_workspace_symbols` keeps its own.
- Check: `make && ./cereal selftest pqmap; echo $?` prints `0`; `tests/lsp/*.json` and `proj_test xref rename
  renamehdr wpos` pass unchanged; the suite: previous count + 1, 0 failed.
- Commit: `lsp: sources in PqFiles, one placement rule, one PqFiles per run (k1 T1)`.

### T2 Readers, writers and code actions (`features.c`, `projq.c`)

Readers:

- `static bool req_pos_in(Req *r, const char *path, const JsonValue *pos, bool end, uint32_t *off);` client offset by
  `pos_to_offset` over `cur` (`pq_file(r->pq, path)`), then `pq_unplace` to the snapshot source
  (`cindex_srcfile(&r->snap->tu.sm, path)`); returns `!touch`, `*off` either way. `end` only for a range's end.
- `cursor(Req *r)` becomes `req_pos_in` on `r->path` and sets `r->modified` when touching; identity requests and
  rename/prepareRename keep calling it. `lsp_completion` calls `req_pos_in` and ignores the result.
- Range ends: `lsp_semantic_tokens_range`, `lsp_inlay_hints`, `lsp_code_action` call `req_pos_in` for each end
  (touch ignored: decision 2) and clamp `end >= start`.
- Follow-ups: `item_macro` and `c_item_resolve` call `req_pos_in` on the item's path (`item_file`'s path).
- Delete `req_loc_in`, `req_loc` (lsp.h:309 and its orphan comment) and `pos_damaged`'s fake `Req` (server.c:1503):
  `pos_damaged` computes its offset as `pos_to_offset(t.file->buf, t.file->size, line, ch, S.enc)`.
- `lsp_signature_help`: the callee name's start `p` (scanned in `r->text`) is unplaced once; that offset goes to
  `index_seq_at` and to `c_sig`, which gains `bool by_name`: when the name touches the span, skip `cindex_decls_at`
  and look the name up among `cindex_visible` at `r->file->size` (file scope; the existing `at > size` guard allows
  it; a local typed inside the span is not found, as today). So the spec's test answers `h(void)`, and the third
  edit's `k(` stays `null`.

Writers:

- Every writer below calls `pq_place` from the file's snapshot `SrcFile` (an extent as two points, the second with
  `end`; the edit is computed once per `PqFile` and source, so per-entry callers such as `c_collect`, `c_calls` and the
  `lsp_references` macro loop pay O(1) after the first), then
  `pq_range`/`pq_location`/`pq_linecol`; a list skips an item that fails (placed before `json_begin_object`), a
  single answer is `null`.
- Ingest: `c_collect` pushes placed `PqLoc`s (a failure is not pushed); `c_sym` places `off, len` and the extent
  `ext_b, ext_e`; `c_calls` places each open-unit site; `lsp_references`' macro and macro-parameter branch (it builds
  `PqLoc`s from snapshot offsets and calls neither `json_pos` nor `json_range`, so the guard cannot see it) places
  `(b - f->base, len)` from that file's `SrcFile` and skips an entry that fails. `pq_key` becomes
  `bool pq_key(PqFiles *fs, const CIndex *ix, uint32_t d, SrcMgr *snap, CIdxKey *out);` (it finds the anchor's
  `SrcFile` by `cindex_srcfile` once `cindex_key` names the path): snapshot to client (`pq_place`), then client to
  disk (`pq_unplace` to NULL); callers `c_project`, `goto_entity`, `rename_plan`, `c_sym`, `item_is`, `c_calls`.
- Writers: `highlight`/`c_highlights`/`lsp_document_highlight`; `goto_entity`'s macro and parameter answers
  (its `json_location` calls, lines 267 and 271; the include target stays offset 0, the file's start in every text,
  written as `pq_range(..., 0, 0)`, so the guard sees no raw writer); `lsp_hover` (range; "defined at" by `pq_linecol`'s line + 1: it prints no
  column, so only the line moves); `c_symbol` and `lsp_document_symbols`'
  macros (extents); `lsp_folding` (extents, lines by `pq_linecol`); `semantic_data` (each token placed before
  encoding; a skipped token leaves `pl`, `pc`, `prev_end` as they were); `lsp_inlay_hints` (`call_args` offsets);
  `lsp_expand_macro` (`json_range`); `call_item` (uri from the `PqFile`) and `spelled_ranges`; `lsp_config_explain`'s
  `line` (the line start, `srcmgr_loc_of(e.file, e.line, 1)`, placed, written as `pq_linecol`'s line + 1: it is 1-based); `rename_blocker`'s message (`pq_linecol`, `path:line + 1` with no column, as today: `proj.expected:122`);
  `lsp_prepare_rename`'s range; `lsp_rename`'s macro edits; `lsp_workspace_symbols`' snapshot candidates, placed
  through their `SrcFile` like project ones (it loads `cur` from the document text or disk: no snapshot).
- `json_location`, `uri_of`, `Req.uri_file`/`uri` and workspace/symbol's fake `Req` are deleted here (their last
  callers: `goto_entity`, twice, and `lsp_workspace_symbols`).
- `TokCache` gains `uint64_t text_hash` (`pq_hash` of the request file), compared in `lsp_semantic_tokens`' `fresh`
  and stored with the data.

Code actions:

- `static const char *diag_key(Arena *a, uint32_t l0, uint32_t c0, uint32_t l1, uint32_t c1, const char *msg);`
  takes the place it keys: `lsp_publish_diagnostics` passes snapshot positions (`loc_to_pos`, allowlisted there),
  `lsp_code_action` passes client positions (`pq_place` of both ends + `pq_linecol`); a diagnostic that fails to place has no key
  and no action: that check comes first and `continue`s before the `seen` push, and `it.key` is set from the local
  key, not `seen.data[seen.len - 1]`. `AFix` is unchanged: `b`, `e` stay snapshot offsets, which `fix_title`
  reads (features.c:3485). `static bool fix_placeable(Req *r, const AFix *fx, size_t n);` is true when every edit
  places and `pq_current` holds for each file; false drops the fix whole, before its action object opens
  (`put_fix_edit` is a void writer inside it and cannot drop). It runs at every `put_fix_edit` caller: the
  per-diagnostic item, enableGroup (3716) and fix-all (3739). `put_fix_edit` places each edit and writes it with
  `pq_range`, the version from `pq_current` where it called `lsp_overlay_version` (the publish path keeps its own).
  `put_diag` gains `PqFiles *fs` (NULL on the publish path: snapshot positions, so the guard still counts it);
  `lsp_code_action` passes `r->pq`.
- Test: none new; transcripts unchanged (identity maps); `fixit*`, `fixall_async`, `pccfg` are the check for the
  code actions. Readers and writers run only on identity maps here (h1 still refuses `fixit_stale`'s ids 3 and 7-10
  before any reader runs); the first real check of the mapping is T3.
- Check: `make`; `tests/lsp/*.json`, all `proj_test` scenarios; suite green, count unchanged.
- Commit: `lsp: answers read and placed through PqFiles; code actions in the client's text (k1 T2)`.

### T3 The client's text; the refusal swap (`projq.c`, `server.c`, `features.c`, tests)

- `projq`: `pq_init(PqFiles *fs, WsDocText doc_text, PosEncoding enc, const char *path, const char *text, size_t len);`
  (the request document, borrowed; `path` NULL for none) replaces the `SrcMgr *` parameter, and `PqFiles.sm` and
  `load`'s snapshot branch go; `load`: the given text, else `doc_text`, else disk. A file with no client text places
  nothing (and hints the sweep). `handle_request` passes `r.path`, `r.text`, `r.text_len`, as does `deferred_run`, so
  `cur` is the request's text there too and `pq_current` and `doc_unchanged` agree; `lsp_workspace_symbols` and
  `pq_selftest` pass NULL.
- `server.c` `handle_request`: `r.text` passed to `pq_init`;
  after the feature runs and before deferral, one `refuse:` tail with (code, message) replaces the rename error
  branch (server.c:1707-1718): `sb.len = 0`, `sb_free(&sb)`, release the snapshot, `cindex_free(cx)`,
  `lsp_cdiags_release`, `pq_free`, `respond_error`, `arena_free`, written once. `r.modified` goes there with -32801
  ("the document changed at the position; its edit is not built yet"); a rename or prepareRename that fails goes
  there with -32801 if `r.modified`, else -32803, as `deferred_run` already chooses. Delete the
  h1 block (the `position`/`range` sniff), `Doc.gen` and its two assignments (`did_open`, `did_change`).
- `features.c`: `rename_plan` (every `p->pf` file) and the macro paths of `lsp_rename`/`lsp_prepare_rename` (every
  ref's file) compare `pq_hash` with the hash of the file's snapshot source (`cindex_srcfile`). A file with no
  snapshot source (project-only: not in the open unit) is skipped, since `pq_current` already guards its edit. A file
  with a snapshot source and no client text (`pq_hash` false), or whose hash differs, sets `r->modified` and fails
  with "the document changed; its edit is not built yet". C-name rename reaches this only after `c_rename_at`'s
  `c_fresh` check (features.c:1621), so the compare is not moved before it (spec decision 6).
- Tests first:
  - `tests/lsp/fixit_stale.json`: notes rewritten; after the first edit ids 3, 7-11 answer mapped (fix on line 2 col
    21-27, references/definition of `counter` on line 0, documentSymbol `h` on line 2). Second held edit (version 3,
    `static int k(int n) { return h(); }` on line 1), then: hover and definition at (2,4) answer `h` on line 2; hover
    at (1,12) is -32801; completion at (1,12) answers (has `counter`); signatureHelp at (1,31) labels `h(void)`;
    documentSymbol `h` range lines 2-2, selection (2,4)-(2,5); semanticTokens/full with `h` on line 2;
    codeAction at (2,21) gives `Replace with 'counter'` at (2,21)-(2,27); rename at (2,4) is -32803 (the C index
    is not fresh while builds are held). Third held edit (`return k();`): signatureHelp at (1,31) is `null`;
    semanticTokens/full again. Release and the final codeAction stay. No folding request here (`typo.c` has no
    multi-line construct: the answer is `[]` throughout; spec decision 6). `--update`, then each hunk checked
    against this list.
  - `tests/lsp/stale_edges.json` (new): `lsp_session.py` turns the project index off by default and gives it no
    compile database or cache, so the first steps are `write` of `tests/lsp/fixit/compile_commands.json` (one entry
    naming the session's `.c`, as `proj.json` does with `$ROOT`), `{"env": {"CEREAL_INDEX_ENABLE": "1"}}`, the
    `initialize` message with `"initializationOptions": {"index": {"cacheDir": ""}}` (memory only: an empty env value
    is ignored, project.c:68, and would fall back to the shared user cache; `sc_private` does the same), and
    `cereal/indexWait` after the first build,
    before the edits. The header becomes a recorded file by being `#include`d from that `.c`. Files are `write`
    steps under `tests/lsp/fixit/` (removed at the end), no new tracked directory. UTF-16 (no `positionEncodings`), a
    document with a mark and an `é` in a line-0 comment, a multi-line `#if` block below the edit, a macro, and a
    header opened, edited and built (an unsaved snapshot), then edited again while builds are held, so it has three
    texts (disk, snapshot, client). Assertions: folding of the `#if` moves by the inserted lines; references from the
    `.c` into the edited header land on the header's new line (anchored through all three texts, recorded by the
    disk's hash); two distant edits (top and bottom) make a hover between them -32801 and drop references between
    them; a macro's references after an edit land on the client's lines; hover on a name after an `é` has its range
    in UTF-16 columns and its "defined at" line (no column is printed) on the client's line; with no edit
    pending, hover on the first name after the mark answers and `pq_current` keeps every fix (the mark is in every text); a held edit that retypes part of a misspelled name (a diagnostic
    whose fix edit then lies in the span) leaves codeAction there with no fix for it; one placed answer each, below a held edit, for documentHighlight, inlayHint, semanticTokens/range, expandMacro,
    incomingCalls, and codeAction with the client's diagnostic (its `diag_key` match); with the edit held,
    `prepareRename` and `rename` on the macro
    answer -32801 (`macro_answers` has no `c_fresh` guard; the hash compare in the C path is a guard that rarely
    fires, since a fresh index means the snapshot has the latest edit). workspace/symbol and a second open document
    stay with the `proj_test` `wpos` and `xref` scenarios.
  - `tests/proj_test.py` `sc_xref`: the retry loop goes; with builds held, references at `line + 2` answer (after
    the 1.5 s wait, `must_wait` still waits while the held build never lands; not refused, and the test's timeout
    allows it) with `mine == [(t0, line + 2, ch)]` and `len(got) == len(want) - 2`.
- Runtime: every request sent while builds are held waits the 1.5 s deadline, and `j_lsp` runs each session twice;
  keep held requests to the listed ones (about 25 in `stale_edges`, 15 in `fixit_stale`: about 2 min added to the
  suite's sum, inference: measure it in the T3 suite run).
- Check: `make`; `python3 tests/lsp_session.py ./cereal tests/lsp/fixit_stale.json` and `stale_edges.json` (both flag
  sets), `python3 -P tests/proj_test.py ./cereal xref` exit 0; suite: count + 2 (the new session's two rows), 0 failed.
- Commit: `lsp: positions in the client's text; refuse only at the edit (k1 T3)`.

### T4 Guard, docs

- `tests/run.sh` `j_poswrite` (row `poswrite`, one check: the l1 guard wants one row per job): an awk over
  `src/lsp/features.c` that tracks the enclosing
  function (its column-0 definition line) and fails on a call to `json_pos(`, `json_range(`, `loc_to_pos(` or
  `srcmgr_linecol(` outside the allowlist `put_diag`, `lsp_publish_diagnostics`, `lsp_publish_inactive`, `c_edited`
  and the helpers' own definitions; the allowlist may only shrink. It does not see a `PqLoc` built from
  unplaced offsets (the `lsp_references` macro branch, T2): that case is tested by `stale_edges`. `json_location` is
  gone since T2.
- Check: `dash -n tests/run.sh`; the job passes, and once by hand fails on a planted call in a scratch copy; suite
  count + 1. No cost run.
- Docs: grep `docs/*.md` for "ContentModified", "retry", "older than the document" and "snapshot is still older".
  Expected hits: `LSP.md` ("Waiting" at 324-327, 490, the CP_SNAP code-action line, the `fixit_stale` description,
  the rename "retry" lines) and `B2_DESIGN.md:668`, `B3_DESIGN.md:664`, which describe the h1 refusal as current: fix
  those two by a link to LSP.md "Waiting", not by restating. Delete `PARKED.md` rows "Requests without a position
  answered from a snapshot older than the document" and "A build that fails". `B5_DESIGN.md` 10.3's table (around line
  1401) and its later restatement (around line 2283): drop the "hash(T_now) == record hash" row; 1422-1424 (the key
  anchor in the current text, an inverse compare) and 2277-2281 (the file text order): link to the spec section 3. Spec and plan `status: done`.
- Commit: `tests: guard request position writers; docs for k1 (k1 T4)`.

## End-state fit

| Change | Location | Replaces | Deletes |
|---|---|---|---|
| placement rule | `csymidx.c` `cindex_edit_place` | `projq.c` `through` (carry paths keep `cindex_edit_map`) | `through` |
| sources, maps, line/col | `projq.c`/`.h` a disk edit and a snapshot edit per `PqFile`, `pq_place`/`pq_unplace` from a `SrcFile *` or NULL with `bool end` (`touch` on unplace), `pq_disk_is`, `pq_hash`, `pq_linecol`, `pq_init(path, text, len)` (T3) | snapshot-first `load`, disk fields, hash-addressed `pq_place` | `fwd`/`rev`, `*_done`, `disk*`, `PqFiles.sm`, the reverse compare, B5 10.3's first row |
| selftest | `projq.c` `pq_selftest`; `main.c` table; `run.sh` `j_selftest` | none | none |
| one `PqFiles` per run | `server.c` `handle_request`, `deferred_run`; `Req.pq` (T1) | per-feature `pq_init` | six `pq_init`/`pq_free` pairs, `RenPlan`'s own `PqFiles` |
| readers | `features.c` `req_pos_in`, `cursor`, signatureHelp, `c_sig(by_name)` | `req_loc_in`, `req_loc` | `req_loc_in`, `req_loc`, `pos_damaged`'s fake `Req` |
| ingest, writers, code actions | `features.c` `c_collect`, `c_sym`, `c_calls`, writers of T2, `diag_key`, `fix_placeable`, `put_fix_edit` (`pq_current`), `put_diag(fs)`; `projq.c` `pq_key(snap)` | `json_*`/`loc_to_pos`/`srcmgr_linecol` in requests; `lsp_overlay_version` in fix edits | `json_location`, `uri_of`, `Req.uri_file`/`uri`, workspace/symbol's fake `Req` |
| semantic token cache | `features.c` `TokCache.text_hash` | key without the text | none |
| refusal | `server.c` `r.modified` after the feature; `features.c` `rename_plan`'s hash compare | h1 | `Doc.gen`, the param sniff |
| guard | `tests/run.sh` `j_poswrite` | none | none |
| tests and docs | `fixit_stale`, `stale_edges`, `proj_test.py` `sc_xref`; LSP.md, B2/B3_DESIGN.md; PARKED.md | h1 expectations, xref retry loop | the two PARKED rows |
