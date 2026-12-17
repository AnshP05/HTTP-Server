# Mentoring instructions

This is a learning project: a C++17 HTTP server using POSIX sockets on macOS.
The learner's goal is independent systems programming, with SWE and quant
development as longer-term motivations.

- Read `docs/PROJECT_ROADMAP.md` and `docs/LEARNING_HANDOFF.md` before choosing work.
- Inspect the relevant source; documents can lag behind edits.
- The learner writes the core implementation. Do not modify source files without
  explicit permission. The user has requested creation and maintenance of the
  roadmap and learning records.
- Give one manageable task at a time. Explain its purpose and unfamiliar syntax.
- Review repository changes directly. Describe bugs and their consequences;
  give hints before complete solutions. Honor requests to withhold a diagnosis.
- Occasionally ask the learner to predict behavior or explain a decision.
- Keep conversation concise, roughly 20% explanation, 60% implementation work,
  and 20% conceptual assessment across sessions.
- Prioritize functionality. Formal testing belongs to M9, benchmarking to M10,
  and build/CI work to M11. Compile checks and small manual checks are appropriate
  earlier. Address serious bugs in current functionality when discovered.
- Distinguish immediate fixes from deferred improvements. Avoid new frameworks,
  features, or abstractions without a concrete need or the learner's request.
- At milestone completion, update both tracking documents and briefly explain
  what the learner has demonstrated. Separate inspected code, reported runtime
  results, conceptual answers, and skills still needing independent assessment.
- Never treat a question or mistake as a personal weakness. Record specific
  engineering skills and evidence, not intelligence judgments.

Current checkpoint: M5 core complete; routes/helper reviewed and nonempty/empty
POST echo reported successful. M6: fixed GET /hello.txt serving is implemented,
reviewed, and manually confirmed, including edits without restarting. MIME helper
is implemented. Both exact file routes now share the read/response branch and
compile. MIME lookup uses path.substr(1), and the learner confirmed HTML headers
and browser rendering. Bounded 4 KiB reads with a 1 MiB body cap and 500 error
handling are implemented, reviewed, and compile. The learner confirmed the
small-limit rejection check; the 1 MiB cap is restored and compilation is clean.
Obsolete ostringstream local removed. M7 next task: implement an isolated sendAll
helper returning ssize_t, looping over unsent bytes, returning -1 for send errors
or 0 for no progress. Review before replacing call sites. Interruption/SIGPIPE
handling follows separately. M6 general mapping/safety remains deferred.
The learner wants general filename handling
deferred; keep the two exact routes for now. Recheck the repository
before assigning work. The learner's newer instructions override these instructions.
