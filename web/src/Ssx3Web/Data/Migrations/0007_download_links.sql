-- Round LW (the launcher's DESIGN.md 2.4, items 1-2): the SSX3+ launcher's download key, linked on /link. A link is
-- one PC's key (dk_ and 32 random bytes); only its SHA-256 is kept, never the key. It can only download the update
-- channel's zips. A link ends when the launcher or the account page unlinks it, an admin ends it, the account is
-- banned or gone, or after 90 days unused; ended links stay 30 days for the account page, then go. An account's
-- deletion deletes its rows. day / day_starts / day_resumes: the per-key daily cap (UTC day).
CREATE TABLE download_links (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    account_id   INTEGER NOT NULL,
    key_hash     TEXT    NOT NULL UNIQUE CHECK (length(key_hash) = 64),
    created_at   TEXT    NOT NULL,
    last_used_at TEXT,
    ended_at     TEXT,
    ended_why    TEXT CHECK (ended_why IN ('launcher', 'account', 'admin', 'banned', 'deleted', 'unused')),
    day          TEXT    NOT NULL DEFAULT '',
    day_starts   INTEGER NOT NULL DEFAULT 0 CHECK (day_starts >= 0),
    day_resumes  INTEGER NOT NULL DEFAULT 0 CHECK (day_resumes >= 0),
    CHECK ((ended_at IS NULL) = (ended_why IS NULL))
) STRICT;

CREATE INDEX download_links_account ON download_links (account_id);

-- A launcher's request to link (RFC 8628's shape, as the hub's device sign-in): the link code is the launcher's
-- secret for polling (only its SHA-256 here), the user code (XXXX-XXXX, consonants) what the rider types or follows
-- on /link. 10 minutes to approve; a code links once ('linked': the launcher took its key). Rows go after an hour.
CREATE TABLE link_codes (
    link_code_hash TEXT    PRIMARY KEY CHECK (length(link_code_hash) = 64),
    user_code      TEXT    NOT NULL UNIQUE CHECK (length(user_code) = 9),
    account_id     INTEGER,
    state          TEXT    NOT NULL CHECK (state IN ('pending', 'approved', 'declined', 'linked')),
    created_at     TEXT    NOT NULL,
    expires_at     TEXT    NOT NULL,
    CHECK ((state = 'pending') = (account_id IS NULL))
) STRICT;

CREATE INDEX link_codes_created ON link_codes (created_at);
