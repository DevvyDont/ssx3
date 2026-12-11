# contracts/

`internal-api.json` is the contract between the hub and the website: the hub's internal API, the one the website's
server calls (round WB1; docs/online/WEB.md 3.5 H2). It is OpenAPI 3.1, written from the hub's own reference,
docs/online/HUB.md section 40 (round LB2). That section is the source: a change to a shape lands there and in
`tools/online/hub_stub.py` first, then here, then in the website's client.

**The API in short** (HUB.md 40.1-40.3):
- JSON over HTTP on a Unix socket: `/srv/ssx3/web/sock/internal.sock` on the alpha VPS (0660, group `ssx3web`).
  Caddy never routes it.
- Every call carries `Authorization: Bearer <SSX3_INTERNAL_SECRET>`. The hub reads the secret on its standard input
  at start, and so does the website (WEB.md 3.6): never an environment variable.
- Every write also carries `X-Actor` (the web user's hub account id) and `X-Reason` (percent-encoded UTF-8). Writes run
  only when the hub has `--internal-writes` (hub.env `SSX3_INTERNAL_WRITES=1`); otherwise they are `403 writes_off`.
- The hub checks the caller, not the person: who may do what is the website's decision.
- Replies may gain fields. The website's client ignores fields it doesn't know.

**The schemas use only these keywords**, so a small validator on either side can check replies with no library:
`type` (one, or a list with `null`), `properties`, `required`, `additionalProperties`, `items`, `enum`, `pattern`,
`minimum`, `maximum`, `minLength`, `maxLength`, `anyOf` (for a reference that may be null) and `$ref`, plus
`description`. No `allOf`: an extended object lists all its fields.

**The tests** (`web/tests/Ssx3Web.Contract.Tests`, `web/build.sh contract`) start the real hub on its deterministic
fixture (`hub_stub.py --fixture`, HUB.md 40.7) and check:
- every operation here has at least one call, and each reply's status and shape match;
- the checks are strict: a field the hub sends that this file doesn't list fails, unless the schema says
  `additionalProperties: true`;
- the bearer and the write headers are checked, and ETags give 304;
- the website's client (`src/Ssx3Web.Hub`) reads the status, and reports a wrong secret or a missing socket as such.

They need `python3` (the standard library only) and Linux, since the socket is AF_UNIX.
