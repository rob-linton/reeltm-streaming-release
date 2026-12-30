# reeltm security

## Scope

The supported example on main is the [C++11 loopback demo](README.md#run-the-example) with a single int32 writer and synthetic samples. The older shared-memory agent, server and Lua workload are historical references. Keep them isolated from real sensors and production services.

The example uses UDP on 127.0.0.1 and has no authentication, encryption, sequencing or delivery guarantee. The decoder checks record layout and bounds. A valid packet does not establish who sent it. Do not publish a listener on an untrusted network. Use synthetic readings in tests and bug reports.

## Report a security issue

Use **Security → Report a vulnerability** on GitHub when it is available. Otherwise contact Rob Linton privately. If you need a private channel, ask for one without describing the issue in public.

Include the revision, affected component and a minimal example using synthetic data. Keep credentials, personal data, captures and private logs out of public issues. Revoke any exposed credential at its issuer.
