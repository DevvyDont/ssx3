-- Round WB6a (WEB.md 3.7 "news_posts", 4 "/news", "/admin/news", Q-WEB11): news and patch notes, written in the admin
-- panel. A post is a draft until published_at is set; a patch note names the released version it is for (the fork's
-- tools/pc/RELEASES). The slug is the post's address and is fixed once the post has been published.
CREATE TABLE news_posts (
    id                INTEGER PRIMARY KEY,
    slug              TEXT NOT NULL UNIQUE CHECK (length(slug) BETWEEN 1 AND 60 AND slug NOT GLOB '*[^a-z0-9-]*'),
    kind              TEXT NOT NULL CHECK (kind IN ('news', 'patch')),
    version           TEXT CHECK ((kind = 'patch') = (version IS NOT NULL)),
    title             TEXT NOT NULL CHECK (length(title) BETWEEN 1 AND 120),
    body_md           TEXT NOT NULL CHECK (length(body_md) <= 20000),
    author_account_id INTEGER NOT NULL,
    author_name       TEXT NOT NULL,
    created_at        TEXT NOT NULL,
    updated_at        TEXT NOT NULL,
    published_at      TEXT,
    was_published     INTEGER NOT NULL DEFAULT 0 CHECK (was_published IN (0, 1))
);
CREATE INDEX news_posts_published ON news_posts (published_at) WHERE published_at IS NOT NULL;
