-- Round WB7c (ASVS V3.3.1): the website's sign-ins, so that signing out ends a session on the server too: a copy of
-- the cookie (in another browser, or taken) stops working at once. Every signed-in request checks its row; a row lives
-- until signed out, the account is deleted, or 8 days pass (the cookie's own limit is 7), when it is pruned.
CREATE TABLE web_sessions (
    id         TEXT    PRIMARY KEY CHECK (length(id) = 32),   -- 128 random bits, in hex
    account_id INTEGER NOT NULL,
    created_at TEXT    NOT NULL,
    ended_at   TEXT                                            -- signed out; null while live
) STRICT;

CREATE INDEX web_sessions_account ON web_sessions (account_id);
CREATE INDEX web_sessions_created ON web_sessions (created_at);
