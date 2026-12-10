/* projq.h - answering from the project index (docs/B5_DESIGN.md 10.3, 10.4, 11).
 *
 * One query holds a PqFiles: the files its answers lie in, each with the text the
 * client has (the request's, an open document's, else the disk's), its line
 * table, and the mapping between that text and the disk text the project's records
 * were built from.  Everything a request finds, from its open unit or from the
 * project, is placed through it and written by it, so there is one position
 * mechanism and one dedupe (path, offset, length).  The workspace/symbol,
 * references, definition, declaration and call hierarchy features share it. */
#ifndef CEREAL_PROJQ_H
#define CEREAL_PROJQ_H

#include "projidx.h"

typedef struct PqFile {
    char *path;
    const char *uri;             /* of path (the files' arena) */
    const char *cur;             /* the text the client has: loaded at first use */
    size_t curlen;
    char *own;                   /* cur's buffer if it was read (else it is borrowed) */
    uint64_t curhash;
    bool open;                   /* cur may differ from the disk's: the request's or
                                  * an open document's text */
    bool loaded, hashed, lines_built;
    bool moved;                  /* not open, and a snapshot read another text: pq_free
                                  * tells lsp_file_changed */
    struct {                     /* the disk's text, read when first needed (open
                                  * only: else it is cur), and its edit to cur */
        const char *text;
        char *own;
        size_t len;
        uint64_t hash;
        CIdxEdit edit;
        bool tried, edit_done;
    } disk;
    struct {                     /* the last snapshot buffer named, and its edit to cur */
        const SrcFile *sf;
        CIdxEdit edit;
    } snap;
    LineTable lines;             /* of cur */
} PqFile;

/* The most project entries (uses, declarations, calls) one query takes from the
 * records; past it the answer is cut (fs->truncated) and the client is told in
 * the log.  A rename needing more refuses. */
#define PQ_MAX_ENTRIES 20000u

typedef struct PqFiles {
    VEC(PqFile *) v;
    PqFile **tab;                /* v's files by path: open addressing, a power of two */
    size_t tabcap;
    PqFile *last;
    size_t budget;               /* entries left of PQ_MAX_ENTRIES */
    bool truncated;              /* an answer was cut at the budget */
    const char *path;            /* the request's document (or NULL) and its text, borrowed: */
    const char *text;
    size_t len;
    WsDocText doc_text;          /* any other open document's (or NULL) */
    PosEncoding enc;
    Arena a;                     /* uris and the keys' strings */
    bool hint;                   /* a file changed behind the index's back (7.3) */
} PqFiles;

/* path, text, len: the request's document and the text its position was read in
 * (borrowed for the run); path NULL for none. */
void pq_init(PqFiles *fs, WsDocText doc_text, PosEncoding enc, const char *path,
             const char *text, size_t len);
void pq_free(PqFiles *fs);          /* also asks for a sweep if fs->hint, tells
                                     * lsp_file_changed of each moved file, and logs
                                     * a cut answer.  Called before the reply is
                                     * sent, so that a client that saw the reply
                                     * finds the rebuild it caused already queued */
PqFile *pq_file(PqFiles *fs, const char *path);

/* Places move between the client's text of f and a source: a snapshot's buffer
 * of f (from, to), or the disk's text (NULL), through the one edit between them
 * (docs/CLIENT_TEXT_DESIGN.md 3).  A range [off, off + len) maps iff it is clear
 * of the edited span; a point (len 0) unless strictly inside it.  At a pure
 * insertion a point moves past the inserted text, unless end (an extent's end
 * point, which stays before).  False: f has no client text, the source has none
 * (no disk file), or the place is inside the span (*out is then its start).
 * An extent is two calls, the second with end; the caller clamps end >= start. */
bool pq_place(PqFiles *fs, PqFile *f, const SrcFile *from, uint32_t off, uint32_t len,
              bool end, uint32_t *out);
/* The reverse, from the client's text to a source.  To the disk with no disk text
 * it is the identity.  *touch (may be NULL): the texts differ and off lies in the
 * span or at either end of it, in the client's text. */
bool pq_unplace(PqFiles *fs, PqFile *f, const SrcFile *to, uint32_t off, uint32_t len,
                bool end, uint32_t *out, bool *touch);
/* Whether a record whose text hashes to fhash was built from f's disk text, as
 * records are: then its places go through pq_place from NULL.  False hints the
 * sweep (the record is stale). */
bool pq_disk_is(PqFiles *fs, PqFile *f, uint64_t fhash);
/* Whether f's client text is the snapshot buffer sf's (false: it has none). */
bool pq_is_snapshot(PqFiles *fs, PqFile *f, const SrcFile *sf);
/* The hash of f's client text; false: it has none. */
bool pq_hash(PqFiles *fs, PqFile *f, uint64_t *out);
/* The LSP line and character (the client's encoding) of off in f's client text;
 * 0, 0 if it has none. */
void pq_linecol(PqFiles *fs, PqFile *f, size_t off, uint32_t *line, uint32_t *ch);

/* The offset in f's client text of an LSP line and character (the client's
 * encoding); false: it has no text. */
bool pq_offset(PqFiles *fs, PqFile *f, uint32_t line, uint32_t ch, uint32_t *off);

/* LSP positions, ranges and locations in the client's text of f. */
void pq_pos(JsonWriter *w, PqFiles *fs, PqFile *f, size_t off);
void pq_range(JsonWriter *w, PqFiles *fs, PqFile *f, size_t off, size_t len);
void pq_location(JsonWriter *w, PqFiles *fs, PqFile *f, size_t off, size_t len);

/* ---- locations, deduplicated ------------------------------------------------ */

typedef struct PqLoc {
    PqFile *f;
    uint32_t off, len;           /* placed in the client's text */
    uint8_t seq;                 /* 0: an open unit's, 1: the project's */
} PqLoc;
typedef VEC(PqLoc) PqLocs;

/* The place alone: (path, offset, length).  pq_loc_order adds seq, so that of two
 * equal places the open unit's comes first. */
int pq_loc_cmp(const PqLoc *a, const PqLoc *b);
int pq_loc_order(const PqLoc *a, const PqLoc *b);
/* Sorted by pq_loc_order, a repeated place dropped (an open unit's wins over the
 * project's). */
void pq_locs_sort(PqLocs *v);
/* The array body: one Location each, in order (call pq_locs_sort first). */
void pq_locs_write(JsonWriter *w, PqFiles *fs, const PqLocs *v);

/* ---- keys ------------------------------------------------------------------- */

/* The key of the open unit's decl d (cindex_key), its strings in fs's arena and
 * its anchor in the disk's text, which is what the records have (snap: the
 * unit's snapshot, whose text the anchor is in; to the client's text, then to
 * the disk's).  False: the anchor is in an edited stretch or in a file snap
 * lacks, so the project has nothing under it (the key is still usable for the
 * open unit). */
bool pq_key(PqFiles *fs, const CIndex *ix, uint32_t d, SrcMgr *snap, CIdxKey *out);
/* A key as hex text (item data) and back; false: not one. */
const char *pq_key_hex(PqFiles *fs, const CIdxKey *k);
bool pq_key_parse(PqFiles *fs, const char *hex, CIdxKey *out);
int pq_key_cmp(const CIdxKey *a, const CIdxKey *b);

/* ---- what the records say about a key --------------------------------------- */

enum { PQ_REF = 1, PQ_DECL = 2, PQ_DEF = 4 };
/* What a rename needs to know about the entries it does not list (R3, R4, R7). */
typedef struct PqBlock {
    const char *why;             /* the first use that cannot be renamed
                                  * (cindex_rename_blocker), at f, off */
    PqFile *f;                   /* where, for why and for the first unplaced entry */
    uint32_t off;
    unsigned ndropped;           /* entries whose text is gone or edited ... */
    PqFile *df;                  /* ... the first, in the record's text */
    uint32_t doff;
} PqBlock;
/* Appends the project's entries for k: the uses (PQ_REF; not those spelled in a
 * #define body) and the declarations or definitions (the others), placed in
 * the client's text.  Takes the index's read lock. */
void pq_entries(PqFiles *fs, ProjIndex *pi, const CIdxKey *k, unsigned what, PqLocs *out,
                PqBlock *blk);
/* R1: some record has an entry of another key at a place the key has one, in
 * the same text of the file (the same header under other macros, 12.1).  The
 * place goes to blk->f, off. */
bool pq_ambiguous(PqFiles *fs, ProjIndex *pi, const CIdxKey *k, PqBlock *blk);
/* Whether some record has the key k, with def: a defining declaration of it. */
bool pq_has(ProjIndex *pi, const CIdxKey *k, bool def);
/* Whether f's text is still the one the answers were made from (a rename's
 * last check): the live document's, else the disk's.  *version: the open
 * document's (-1: none given), -2: it is not open. */
bool pq_current(PqFiles *fs, PqFile *f, long long *version);
/* "path:line:column" of off in the client's text of f. */
void pq_where(PqFiles *fs, PqFile *f, uint32_t off, char *buf, size_t bufsz);

/* A function or variable as a call hierarchy item: where it is declared (its
 * definition if the project has one). */
typedef struct PqSym {
    CIdxKey key;                 /* strings in fs's arena */
    PqFile *f;                   /* NULL: no place is known */
    uint32_t off, len;           /* the name */
    uint32_t ext_b, ext_e;       /* the whole declaration */
    int64_t d;                   /* the open unit's decl (and ev its event), else -1 */
    uint32_t ev;
    bool def;
} PqSym;
typedef struct PqCall {
    PqSym other;                 /* the caller (incoming) or the callee (outgoing) */
    PqLoc site;
} PqCall;
typedef VEC(PqCall) PqCalls;

/* Appends the project's calls to (incoming) or from key k; other.f is NULL where
 * the project has no declaration at hand (pq_sym fills it). */
void pq_calls(PqFiles *fs, ProjIndex *pi, const CIdxKey *k, bool incoming, PqCalls *out);
/* Fills sym.f and its places from the project's declarations of sym.key. */
void pq_sym(PqFiles *fs, ProjIndex *pi, PqSym *sym);

int pq_selftest(void);   /* `cereal selftest pqmap`: placing and unplacing between texts */

#endif
