# OpenCode mentor files (R7-2, tracked)

Out-of-app mixing/mastering mentor for raw-radio-studio: an **opencode skill**
and **read-only subagent** (`FR-MM-16`, `NG12` — no model or Assistant is built
into the studio). They are kept here, in the repository, and **copied or
symlinked** into a local opencode config; nothing is installed automatically and
no credentials/addresses live here.

```
mentor/opencode/
  skills/studio-mentor/SKILL.md    # triggers, read order, grounding rules
  agents/studio-mentor.md          # read-only subagent (no edit/shell/web)
```

## Install (project-local, opencode v2 layout)

opencode v2 discovers project skills under `.opencode/skills/<id>/SKILL.md` and
agents under `.opencode/agents/<name>.md` (global equivalents are
`~/.config/opencode/skills/` and `~/.config/opencode/agents/`). From the studio
repository root:

```bash
mkdir -p .opencode/skills .opencode/agents
cp -R mentor/opencode/skills/studio-mentor .opencode/skills/
cp mentor/opencode/agents/studio-mentor.md .opencode/agents/
# or symlink instead of copying:
# ln -s "$PWD/mentor/opencode/skills/studio-mentor" .opencode/skills/studio-mentor
# ln -s "$PWD/mentor/opencode/agents/studio-mentor.md" .opencode/agents/studio-mentor.md
```

Keep `.opencode/` local: it is listed in the studio `.gitignore` — do not commit
generated copies or local configuration. The tracked source of truth for the
mentor files is this directory (`mentor/opencode/`).

The agent's v2 `permissions` deny `edit`, `shell`, Code Mode (`execute`),
`subagent`, `webfetch`, `websearch` and reads of `.env*` files; only read-only
discovery tools remain.

## Use

1. Operator exports the session context (the mentor/agent cannot run shell):
   `raw-radio-studio --open-project <session-dir> --export-context`
   → `<session>/studio/mentor/context.json` (or a path argument). The export is
   read-only: it does not change the session, `raw/` or `record.json`.
2. Start opencode in the studio repository (or with access to the session copy
   and `docs/MIXING_GUIDE.md`) and ask for mixing/mastering advice. The
   `studio-mentor` skill is triggered by mentor/mixing/mastering/context.json
   questions; the `studio-mentor` subagent can be invoked explicitly.
3. Verify the context file with `python3 scripts/check-mentor-context.py
   <context.json>` (schema + no secrets/state/absolute paths). Acceptance cases
   live in `mentor/acceptance/README.md`.

## Local model (Ollama) — owner's choice, outside the repo

The mentor's model is **not pinned here** and no endpoint/login is stored in
this repository. Use a tool-calling model; the owner chooses and pulls one for
the machine that runs Ollama (the plan notes that the box's current vision
model lacks tool-calling). On that machine:

```bash
ollama list                 # what is installed
ollama pull <model-name>    # a tool-calling model chosen by the owner
```

Point your **local** opencode configuration at the local Ollama endpoint using
the placeholder `http://<ollama-host>:11434` — never commit the real host,
credentials or provider tokens. The studio binary itself makes no network calls
(`JUCE_USE_CURL=0`) and does not know about the model.

## Do not commit

- real hostnames/IPs/logins/tokens/API keys (`.env`, private notes, `opencode.json` with credentials);
- generated `.opencode/` copies if your local setup mixes them with personal config;
- session data (`studio/mentor/context.json` of a real concert) or any `raw/` material.
