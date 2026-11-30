# IP filter

Show and change the IP filter of the Cloud in the active session, which decides from which IP addresses clients can connect.

The *whitelist* holds addresses that are always allowed and the *blacklist* addresses that are always blocked. Every other address depends on the *mode*:

- *Allow all addresses except blacklisted ones* lets in every address that is not blacklisted
- *Allow whitelisted addresses only* lets in only whitelisted addresses

Write one entry per line, either a single address (`192.168.1.10`, `2001:db8::1`) or a subnet in CIDR notation (`10.0.0.0/8`, `fd00::/8`). An invalid entry is reported below the lists and the rules cannot be applied until it is corrected.

Changes take effect in the Cloud after *Apply*, for all its ports at once. *Refresh* loads the rules from the Cloud again and discards changes that were not applied.

Rules can be changed only after they were loaded from the Cloud. By default only the root user may view and change them.

The Cloud refuses rules which would block the address this client connects from, and reports why. Other clients are not protected: in the mode *Allow whitelisted addresses only* every address that is not whitelisted is refused, including `cloud-tool` and scripts running on the Cloud server, unless `127.0.0.1` or `::1` is whitelisted. The rules cannot be applied with this mode and an empty whitelist, which would block every client.
