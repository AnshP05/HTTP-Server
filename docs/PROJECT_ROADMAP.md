# HTTP server scope and roadmap

Last inspected: 2026-12-16. This is a living plan, not a claim of full HTTP compliance.

## Objective and boundaries

Build and understand an HTTP/1.1 server from scratch in C++17 with POSIX TCP
sockets on macOS. The learner implements, debugs, explains, and eventually
measures the system. The tutor reviews and guides one task at a time.

Essential project behavior:

- Accept TCP clients, accumulate bytes, parse requests, and reject malformed input.
- Support a documented HTTP subset with Content-Length framing and explicit
  rejection of Transfer-Encoding. Keep one request per connection and
  `Connection: close` as the baseline.
- Route `GET /` and `POST /echo`, generate correct dynamic responses, and serve
  static files from a restricted document root with appropriate MIME types.
- Handle partial I/O, disconnects, errors, timeouts, and descriptor ownership.
- Introduce bounded concurrency through a thread pool with clear synchronization.
- Add formal checks, measurement, and justified optimization after functionality.
- Finish with reproducible builds, basic CI, a framework comparison, and an
  independent explanation and implementation assessment.

Optional extensions require an explicit scope decision: keep-alive, pipelining,
chunked transfer encoding, TLS, HTTP/2 or HTTP/3, nonblocking event loops/kqueue,
lock-free queues, zero-copy file transfer, custom allocators, authentication,
databases, cloud deployment, and trading-system features. Framework comparison
in M11 does not replace this implementation with a framework.

## Progress and estimates

“Core complete” means the present implementation and available manual evidence
meet the immediate milestone; it does not imply exhaustive validation or
independent mastery. Estimates are remaining active coding/debugging hours with
mentoring support, excluding breaks. They are planning ranges, not deadlines.

| Stage | Essential deliverables and skills | Current evidence/status | Remaining difficulty | Remaining hours |
| --- | --- | --- | --- | --- |
| M0 — Environment and C++ | C++17 compile workflow; editor configuration; strings, references, enums, sizes, and basic debugging | Foundations in progress; C++17 configured, syntax checks pass; independence still being assessed | Low–medium, ongoing | 1–3 focused, then ongoing |
| M1 — TCP lifecycle | socket/bind/listen/accept; addresses, ports, descriptors, network byte order | Core complete in source and reported runs; independent explanation still to assess | — | 0 new implementation |
| M2 — TCP communication | recv/send, byte counts, accumulation, EOF; historical echo exercise | User reports echo exercise completed; current HTTP code demonstrates communication, not the historical echo version | — | 0 new implementation |
| M3 — Basic HTTP | Request/status lines, headers, CRLF, basic responses | Core complete; user reported successful curl requests | — | 0 new implementation |
| M4 — Parser | Request-line/header/body parsing; limits; Content-Length validation; Complete/Incomplete/Invalid; main-loop integration | Core complete; manual split-body and invalid-length results reported. Protocol validation remains partial | Medium | 0.5–2 targeted follow-up |
| M5 — Routing and dynamic responses | GET /; POST /echo; correct body lengths; shared response representation/formatting when useful | Core complete: routes/helper reviewed; GET/404 and nonempty/empty POST echo confirmed by user | — | 0 new implementation |
| M6 — Static files | Restricted document root, file reads, MIME mapping, missing files, traversal/symlink safety, file-size bounds | Starting: next task is serving one fixed text file, before general path mapping | Medium–high | 4–8 |
| M7 — Robust I/O and ownership | Send-all loop, interruptions, disconnect/SIGPIPE handling, timeouts, cleanup/RAII, consistent errors | Basic EOF/error/close handling exists; robust behavior not implemented | High | 5–10 |
| M8 — Concurrency | Threading, bounded worker pool/queue, synchronization, ownership, shutdown, connection limits | Not started; current server handles one client at a time | High | 8–16 |
| M9 — Formal verification | Restore parser tests; unit/integration/edge cases for framing, routing, files, I/O, concurrency; sanitizer checks | Old test_http.cpp exists but is stale; formal work deferred | Medium–high | 5–10 |
| M10 — Performance | Repeatable workloads; throughput and latency distribution; profiling; measured optimization | Not started | High | 6–12 |
| M11 — Production engineering | Reproducible build, basic CI, release/configuration/logging review, framework comparison, documented operational limits | Not started; does not imply public deployment or production readiness | Medium–high | 4–8 |
| M12 — Independent assessment | Explain complete byte flow, diagnose unseen bugs, implement a small change independently, defend benchmark conclusions | Not started; ongoing conceptual questions supply preparation, not a final assessment | High | 2–4 |

## Milestone completion checks

- M0: independently build/restart the intended executable and explain the main
  C++ constructs used in the project.
- M1–M3: explain socket lifecycle and trace a client request/response through it.
- M4: wait for missing bytes, reject invalid framing, obey limits, and route only
  complete requests. Revisit supported version/Host/header syntax policy before
  treating protocol validation as complete.
- M5: GET / returns Hello; POST /echo returns the received body; unmatched routes
  return 404; lengths match actual body bytes, including an empty body.
- M6: serve allowed files with suitable types; missing/forbidden paths have
  defined behavior; encoded paths and symlinks cannot escape the document root.
- M7: short writes, interrupted calls, slow/disconnected clients, and errors have
  defined behavior; descriptors are released on every exit path.
- M8: multiple clients make progress concurrently with bounded resources; explain
  queue ownership, locks, shutdown, and race avoidance.
- M9: meaningful automated cases cover the implemented behavior and discovered
  regressions. Do not assert compliance beyond the supported subset.
- M10: record workload, machine/configuration, repeatable baseline and subsequent
  measurements; justify optimizations with profiles and correctness evidence.
- M11: another person can build/check the project; CI runs relevant checks;
  explain operational limits and tradeoffs against an existing framework.
- M12: perform the assessment without step-by-step solutions; record strengths,
  remaining gaps, and a final handoff for future study.

## Current checkpoint and next task

The latest production-source syntax check passed with no warnings:

```sh
clang++ -std=c++17 -Wall -Wextra -fsyntax-only main.cpp http.cpp
```

This check does not rebuild `server`, exercise runtime behavior, or validate
`test_http.cpp`. Build the current executable separately:

```sh
clang++ -std=c++17 -Wall -Wextra main.cpp http.cpp -o server
```

Implemented: respond(clientSocket, request, status) in main.cpp handles invalid
input with 400, GET / with Hello, POST /echo with request.body, and unmatched
routes with 404. It returns the send result. Main filters Incomplete, reports
send results, and closes the connection. The helper also logs complete requests.
Both 200 branches calculate Content-Length from the body; their formatting is
duplicated and can be extracted when useful.

M5 core complete: learner confirmed the empty POST echo check returned the
expected response. This complements the prior nonempty echo, GET, and fallback
404 reports. Formal regression coverage remains M9 work.

Next task (M6): create a small public/hello.txt and serve that exact file for
GET /hello.txt with text/plain and a calculated length. Preserve existing routes.
Teach binary file input and reading bytes into a string; handle open failure
with 404. Launch from the project root for the relative path. Do not construct
filesystem paths from request input yet. General mapping, MIME types, file-size
bounds, read-error policy, and traversal/symlink safety follow in separate steps.

## Known limits and deferred work

- Dynamic response construction and helper are inspected and compile; nonempty
  and empty POST echo checks succeeded according to the learner.
- send currently runs once per response; partial writes and SIGPIPE remain M7
  work. A positive return does not establish full transmission or client receipt.
- Request-line validation mainly checks spacing. HTTP version, request-target,
  Host requirements, full header-name token syntax, and header-value controls
  need a deliberate supported-subset policy. Space/tab rejection in names is
  implemented, but it is not complete header grammar validation.
- Duplicate headers are all rejected as the present conservative policy. There
  is no keep-alive or tracking of consumed bytes for subsequent requests.
- There are no connection timeouts or concurrent workers; one slow client can
  occupy the blocking server. Body allocation is capped at 1 MiB and request
  heads at 8192 bytes, but general resource management still needs review.
- test_http.cpp assumes the old boolean parser API and contains a request-line-only
  success case that no longer fits full-request framing. Update it in M9 unless
  the learner asks earlier.
- Static file serving and concurrency each require their own correctness review
  when introduced; do not postpone safety essential to those features.

## Maintenance

After a reviewed milestone, update the table, evidence, current task, and learning
handoff. Re-estimate when needed. Record user-reported checks as reported, and
never mark an unperformed assessment as passed. Expand scope only on request.
