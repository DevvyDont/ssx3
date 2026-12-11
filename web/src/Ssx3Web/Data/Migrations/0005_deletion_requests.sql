-- Round WB7a (WEB.md 4 "/account", Q-WEB8): a rider's request to delete their account, made on /account with a typed
-- confirmation. An admin carries it out (the hub deletes the account; its runs stay as "Deleted rider") or closes it
-- with a reason; the rider can withdraw it while it is open. At most one open request per account. Once the account
-- is deleted, the request keeps only its number and the dates: the name is emptied.
CREATE TABLE deletion_requests (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    account_id   INTEGER NOT NULL,
    name         TEXT    NOT NULL CHECK (length(name) <= 40),      -- the rider name when asked; '' once deleted
    requested_at TEXT    NOT NULL,
    state        TEXT    NOT NULL CHECK (state IN ('open', 'withdrawn', 'done', 'closed')),
    handled_at   TEXT,
    handled_by   INTEGER,                                          -- the staff account; null when the rider withdrew
    note         TEXT    NOT NULL DEFAULT '' CHECK (length(note) <= 200),
    CHECK ((state = 'open') = (handled_at IS NULL))
) STRICT;

CREATE UNIQUE INDEX deletion_requests_open ON deletion_requests (account_id) WHERE state = 'open';
CREATE INDEX deletion_requests_state ON deletion_requests (state, id);
