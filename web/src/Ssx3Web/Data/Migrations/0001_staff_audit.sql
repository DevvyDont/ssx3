-- Round WB3 (WEB.md 3.7): staff, their permissions, and the audit log.
-- The root admin is not here: the box's configuration names them (3.6), and no row can change that.

CREATE TABLE staff (
    account_id INTEGER PRIMARY KEY,                   -- the hub account id
    preset     TEXT    NOT NULL CHECK (preset IN ('moderator', 'admin', 'custom')),
    granted_by INTEGER NOT NULL,                      -- the hub account id of the root admin who made the change
    granted_at TEXT    NOT NULL,                      -- UTC, ISO 8601 to the second
    updated_at TEXT    NOT NULL
) STRICT;

CREATE TABLE staff_permissions (
    account_id INTEGER NOT NULL REFERENCES staff (account_id) ON DELETE CASCADE,
    permission TEXT    NOT NULL,
    PRIMARY KEY (account_id, permission)
) STRICT;

-- Append-only: the triggers refuse every UPDATE and DELETE, whatever the code says.
CREATE TABLE audit_log (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,
    at               TEXT    NOT NULL,                -- UTC, ISO 8601 to the second
    actor_account_id INTEGER NOT NULL,
    actor_name       TEXT    NOT NULL,                -- the rider name when it happened
    action           TEXT    NOT NULL,                -- such as maintenance.on, staff.set
    target           TEXT    NOT NULL,                -- such as account:1030, or "" for the server
    reason           TEXT    NOT NULL,
    detail           TEXT    NOT NULL,                -- what was set: a staff member's permissions, a message
    result           TEXT    NOT NULL,                -- ok, denied, or the hub's status and error word
    request_id       TEXT    NOT NULL                 -- the X-Request-Id the hub logged with it
) STRICT;

CREATE INDEX audit_log_actor ON audit_log (actor_account_id, id);
CREATE INDEX audit_log_action ON audit_log (action, id);

CREATE TRIGGER audit_log_no_update BEFORE UPDATE ON audit_log
BEGIN
    SELECT RAISE(ABORT, 'audit_log is append-only');
END;

CREATE TRIGGER audit_log_no_delete BEFORE DELETE ON audit_log
BEGIN
    SELECT RAISE(ABORT, 'audit_log is append-only');
END;
