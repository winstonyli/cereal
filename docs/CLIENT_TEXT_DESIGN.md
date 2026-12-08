---
status: active
---
# Answers in the client's text (k1, m1)

## 1. Problem

The LSP server analyses a *snapshot*: the unit built from the open documents' texts as they were when its build started
(`overlay_capture`, `server.c`). A request arrives in the client's *current* text. When the two differ (the edit's build
is still running after the 1.5 s wait, or it failed), positions are read and written in the wrong text: h1 (`f581388`)
refuses requests with a top-level `position` or `range`, and the rest is PARKED "Requests without a position" (m1) and
"A build that fails".

## 2. Idea

Every position the server reads from or writes to the client is in the client's current text of that file; analysis
stays on the snapshot. Between them sits the edit `cindex_text_edit` finds between the snapshot's text of a file and the
client's (common prefix and suffix, widened to identifiers), the primitive `pq_place`, the index carry and the
diagnostics carry already use. Offsets outside the changed span map exactly both ways. A held, a slow and a failed build
are one case to a request.

The limit is one span per file (decision 1). A failed build still costs each request the 1.5 s wait (`must_wait`), as
today.

## 3. Sources in `PqFiles`

`PqFiles` (`projq.c`) owns "the text the client has" for project answers. `pq_place(fs, f, fhash, off, len, &out)` takes
a place in the text whose hash is `fhash` and returns it in `f->cur`; today the texts are `cur` and the disk (`fwd`/`rev`),
and `cur` is loaded as the snapshot's buffer first (`load`), so snapshot offsets pass unchanged. The change:

- `cur` is the client's text only, without a byte order mark (as the snapshot and `lsp_doc_state` strip it). The
  request's document is seeded with `r->text`, which `handle_request` now copies from after the mark (under `S.m`, with
  the snapshot; `doc_unchanged` compares past the mark too), so signatureHelp's scan, `cur` and its hash share one
  coordinate system; other open documents come
  through `doc_text`, else disk, and `load` strips the mark from those.
  A file with no client text (deleted, a closed untitled document) places nothing.
- A *source* is `{hash, text, len, edit}`; a `PqFile` keeps a few. The disk is one (lazy, as now). `pq_src(fs, f,
  SrcFile *)` registers a snapshot's buffer and returns its hash; `pq_place` and `pq_unplace` (back to a source, by hash)
  are the only maps. The back edit is the forward one with `old_end` and `new_end` swapped (`cindex_text_edit` treats its
  texts alike; the selftest pins it), so the second compare per file goes.
- **The rule**, one function beside `cindex_edit_map` (`csymidx.c`), replacing `through`: a range `[off, off+len)` maps
  iff it ends at or before `pre` or starts at or after the old end; a point maps unless strictly inside
  (`pre < p < old_end`), and inside it fails with `*out = pre`. At a pure insertion (`pre == old_end`) a lone point
  moves past the inserted text (`cindex_edit_map` today keeps it before, which puts `h` on the blank line in
  `fixit_stale`). An *extent* (a symbol's, a fold's, a call item's, a request range read back) maps its ends apart,
  the start like a lone point and the end staying before an insertion, clamped to `end >= start`: `pq_extent` and
  `pq_unextent` beside `pq_place` and `pq_unplace` (exported), so no caller passes a side.
- Lifetime: one `PqFiles` per run of a feature, made and freed in `handle_request` (every exit) and in `deferred_run`;
  nothing is copied into `DeferredReq`. The per-feature `pq_init`s (goto, type definition, references, call hierarchy,
  `rename_plan`) use it. workspace/symbol keeps its own and registers each candidate's buffer as a source.

## 4. Reading positions

A new client reader, `req_pos_in(r, path, pos, &off)` (`features.c`, and `req_range_in` over `pq_unextent`), replaces `req_loc_in` and `req_loc` in every
request: `cursor()`, the range ends, and the call hierarchy follow-ups (another file's `PqFile` from the request's
`PqFiles`). `req_loc` keeps reading snapshot text for `pos_damaged` alone (below). It maps `params.position` and range
ends: client offset (`pos_to_offset` over `cur`), then
`pq_unplace` to the snapshot source. It returns whether the point is clear of the span and, either way, the snapshot
offset (`pre` when it is not). A point *touches* the span when the texts differ and `pre <= p <= new_end` (inclusive: a
cursor at the end of a typed identifier is on it). Only identity requests (hover, definition, declaration, type
definition, references, highlight, prepareCallHierarchy, expandMacro, configExplain) act on it: they set `r->modified`
when their position touches the span, and `handle_request` answers ContentModified after the feature runs and before
deferral, discarding the output (`sb.len = 0`, release snapshot, check and copied diagnostics, `pq_free`, free the
arena); a feature that fails with `r->modified` set (rename, prepareRename) gets -32801 from its error branch too, as
`deferred_run` already gives. Every other reader uses the offset as given (decision 2): completion, range ends (the
parts outside the span are answered), and call hierarchy follow-ups, whose `item.selectionRange.start` was recorded in
an older client text and which fall into their fallbacks (`data.c`, the name scan) when it misses.

signatureHelp unplaces the callee name's start, scanned from `r->text`, once, and uses that offset for `index_seq_at`
(the macro lookup) and `c_sig`. A name touching the span (it may be the edited identifier) is looked up by its visible
name: `c_sig` takes a flag that skips its `cindex_decls_at` step, since `pre` can land on another decl's name.

`pos_damaged` (the CP_POS wait) is unchanged: it runs only once `s->gen >= u->want`, when the snapshot has the
document's text (`must_wait`).

## 5. Writing positions

- Snapshot offsets become client offsets where they enter `PqLoc` and `PqSym`, before `pq_locs_sort` compares them with
  placed project entries: `c_collect`, `c_sym`, `c_calls`; an entry that fails is not pushed. `pq_key` takes the
  snapshot's `SrcFile` and anchors keys in the disk text (snapshot to client, then client to disk).
- The other request writers move from `json_pos`/`json_range`/`json_location`/`loc_to_pos` to `pq_place` plus
  `pq_range`: hover (range, and the "defined at" line), highlights, documentSymbol (C and macro), folding, semantic
  tokens, inlay hints (`call_args`), expandMacro, macro call items and `spelled_ranges`, the include target,
  configExplain's `line`, rename's blocker message, the code action's diagnostic fallback. A list skips an item that
  fails; a single answer is null.
- Semantic tokens map each token before encoding; a skipped token leaves the running previous position as it was.
- `TokCache` adds the hash of `r->text` (the request file's `cur` hash) to its key. `put_fix_edit` takes its version
  from `pq_current` as `rename_write` already does (the live version only when the live text's hash is `cur`'s; else
  the fix is dropped), so an edit is never labelled with a version newer than the text it was made in.
- Code actions key diagnostics in client positions (`diag_key` takes the place it keys, placed by the caller; the
  publish path passes snapshot positions), so they match the client's `context.diagnostics`. A fix
  with an edit that fails is dropped whole.
- Rename and prepareRename refuse (ContentModified) when any file they touch has a snapshot source that differs from its
  client text: the symbol may occur in text the snapshot never saw. `c_fresh` still guards the index; the deferred
  fix-all keeps its refusal.
- Notifications (`lsp_publish_diagnostics`, `lsp_publish_inactive`, `put_diag`) are unchanged: snapshot positions with
  the snapshot's overlay version, which the client places or drops.

## 6. Tests

- `tests/lsp/fixit_stale` (builds held; a failed build takes the same path). Its blank-line edit stays as the pure
  insertion (`h` on line 2); a second held edit types `static int k(int n) { return h(); }` on the blank line, and a
  third retypes the call `h(` as `k(`. The `static` keeps the common prefix at `int counter;\n` (with `int k` the prefix
  would run through `int ` into `h`'s line), so after each edit the span is one pure insertion at offset 13, the start
  of `h`'s line, and `h` stays outside it. After the second edit: hover and definition on `h` answer on line 2; hover
  at the end of `k` is refused and completion there answers; signatureHelp inside `h(` answers `h`'s signature;
  documentSymbol gives `h` lines 2 to 2 (its start moves past the insertion); semantic tokens and folding are in new
  positions; a fix lands on line 2; rename is refused. After the third: signatureHelp inside `k(` (not in the snapshot)
  answers null, not `h`'s; semantic tokens again. The header-open step stays.
- `proj_test xref`: references with builds held answer mapped locations, no retry loop.
- Selftest `pqmap` (`main.c`'s table and `tests/run.sh`'s selftest loop): forward then back is the identity outside the
  span, the boundaries of the rule, a missing client text fails.
- Guard: `tests/run.sh` fails if `features.c` calls `json_pos`, `json_range`, `json_location`, `loc_to_pos` or
  `srcmgr_linecol` outside `json_pos`, `json_range`, `put_diag`, `lsp_publish_diagnostics`, `lsp_publish_inactive` and
  `c_edited` (an allowlist that can only shrink).
- Cost: `CEREAL_LSP_STATS` before and after on `tests/lsp` and the corpus (expected about 1 ms per MB touched,
  inference).

## 7. End-state fit

| Change | Location | Replaces | Deletes |
|---|---|---|---|
| sources and the rule | `projq.c`/`.h`, `csymidx.c` | snapshot-first `load`, `through` | `fwd`/`rev`, `*_done`, `disk*`, `PqFiles.sm`, the reverse compare |
| one `PqFiles` per run | `server.c` `handle_request`, `deferred_run` | per-feature `pq_init` | those inits |
| reading | `features.c` `req_pos_in` (cursor, range ends, call hierarchy follow-ups), signatureHelp | `req_loc_in`, `req_loc` in requests (`req_loc` stays for `pos_damaged`) | `req_loc_in` |
| ingest, writers | `features.c` `c_collect`, `c_sym`, `c_calls`, `pq_key`, request writers, `diag_key`, workspace/symbol | `json_*`/`loc_to_pos` in requests | their request uses, workspace/symbol's fake `Req` |
| fix edit version | `features.c` `put_fix_edit` (`pq_current`) | `lsp_overlay_version` in fix edits | that use |
| refusal | `server.c` (`r->modified`) | h1 | `Doc.gen`, the param sniff |
| tests and docs | `tests/lsp/fixit_stale`, `proj_test.py`, `main.c` selftest table, `tests/run.sh`; LSP.md ("Waiting", the CP_SNAP code-action line, the `fixit_stale` description, the rename "retry" lines) | the h1 expectations and text | the two PARKED rows |

## 8. Decisions (2026-12-08)

1. Span granularity: one prefix/suffix span per file. Two distant edits (an include at the top, typing at the bottom)
   make one span from the first to the last, unanswerable until a build lands; after a failed build it only grows.
   Rejected: the didChange edit log since the snapshot's version
   (per-document state kept in step with overlays, a second map); a line diff giving several spans (a diff per request,
   a second mapping primitive).
2. A request position touching the span: identity requests are refused (ContentModified); completion and signatureHelp
   answer from the offset given. Rejected: refuse all (no completion while a build runs); answer identity requests by
   visible name (ambiguous with locals and shadowing, so confidently wrong).
