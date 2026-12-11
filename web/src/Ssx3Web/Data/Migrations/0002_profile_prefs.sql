-- Round WB4 (WEB.md 4 "/riders/{name}", Q-WEB9): a rider's profile settings, kept by the website. A rider with no
-- row has the defaults: their recent races are public on their profile.
CREATE TABLE profile_prefs (
    account_id   INTEGER PRIMARY KEY,
    races_public INTEGER NOT NULL DEFAULT 1 CHECK (races_public IN (0, 1)),
    updated_at   INTEGER NOT NULL
);
