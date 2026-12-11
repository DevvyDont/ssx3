-- Round WB6b (WEB.md 4 "/get", Q-WEB7): who downloaded which client build from /get, for the admin panel: a count per
-- account and build, with the first and last time. Nothing else about a download is kept.
CREATE TABLE downloads (
    account_id  INTEGER NOT NULL,
    download_id TEXT NOT NULL CHECK (length(download_id) BETWEEN 1 AND 64),
    count       INTEGER NOT NULL CHECK (count >= 1),
    first_at    TEXT NOT NULL,
    last_at     TEXT NOT NULL,
    PRIMARY KEY (account_id, download_id)
);
