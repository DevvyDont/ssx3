The SSX3+ launcher's trusted public keys (round L1c1; notes/launcher/RELEASE.md 3 and 6, DESIGN.md 2.2).

  release.pub.pem   the release key's public half: signs every release (tools/pc/sign_release.sh)
  backup.pub.pem    the backup key's public half: signs a recovery launcher only (its private half lives offline)

ECDSA P-256 public keys, PEM (SubjectPublicKeyInfo). Only public halves are ever here: never a private key, a
passphrase or anything from the offline stick. They are made at the user's key sitting (RELEASE.md 6); until then
this folder holds only this file, and sign_release.sh and release.sh --finish refuse without --keys. The launcher
compiles these files in (L1c2): changing one is a launcher release.
