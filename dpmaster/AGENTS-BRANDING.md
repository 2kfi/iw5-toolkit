# AGENTS-BRANDING.md — REA-IW5 Server

> Agent instructions for server identity, operator interfaces, documentation, logs, and administrative surfaces.
> This file governs the server repository. Follow it whenever creating or changing the server README, admin UI, configuration examples, logs, dashboards, diagrams, package metadata, or other operator-facing materials.

## 1. Product identity

**Project / umbrella name:** REA-IW5  
**Product name:** REA-IW5 Server  
**Descriptor:** Private IW5 compatibility services.

Use **REA-IW5 Server** on first mention in formal documentation. In architecture descriptions, **server** or **services backend** is acceptable when unambiguous.

The server is an independent community project. It is not an official service or product of Activision, Infinity Ward, Valve, Steam, AlterWare, or any other game, platform, or upstream project owner. Do not use language or visual assets that imply official status, endorsement, or access to official infrastructure.

Do not invent an expansion for “REA”. Treat it as a project name unless the maintainers explicitly define it.

## 2. Positioning and promise

The server should be presented as **self-hosted infrastructure for privately operated IW5 environments**. Its brand should communicate predictability, observability, configurability, and responsible operation.

Prioritize:

1. **Protocol accuracy:** describe only services and behavior that are implemented or explicitly planned.
2. **Operational clarity:** make configuration, health, logs, and failure states understandable.
3. **Security-conscious defaults:** avoid exposing secrets or privileged interfaces unnecessarily.
4. **Modularity:** keep distinct service roles and integrations clearly separated.
5. **Honest compatibility:** publish exact tested scope and known limitations.

Preferred description:

> REA-IW5 Server provides configurable compatibility services for privately hosted IW5 environments.

Do not claim “complete Demonware replacement”, “official master server”, “full Steam replacement”, “production-ready”, “secure by default”, or “fully compatible” unless the maintainers have evidence supporting that exact claim.

## 3. Service boundaries and terminology

The brand and documentation must preserve the distinction between these components:

- **REA-IW5 Server:** this repository's backend implementation.
- **Master server:** discovery, registration, and server-list functions, only where implemented and verified.
- **Demonware-facing compatibility services:** individual game-service protocols or behaviors that the client is confirmed to require. Name the supported service and version/scope precisely where known.
- **SAPIE:** a separate Steam API replacement project. Refer to an adapter or supported interaction as “SAPIE integration” only when implemented and tested. Do not imply that SAPIE is a Demonware implementation.
- **Steam API compatibility:** a separate API compatibility concern from Demonware-facing network services.
- **Dedicated game server:** the gameplay-hosting process. Do not imply that the REA-IW5 Server hosts gameplay unless it actually does.

A master server is not automatically a Demonware backend. A Steam API replacement is not automatically a Demonware replacement. Do not collapse these roles in diagrams, configuration names, log prefixes, or marketing copy.

Use “Demonware-compatible” only for specific, implemented, tested protocol behavior. Document the scope and limitations beside the claim. If the protocol is only partially understood, label the result as experimental or incomplete.

## 4. Visual identity

### 4.1 Overall direction

Use a **quiet infrastructure / developer-tool** visual language. This is an operator-facing backend, not a game-themed control room, military dashboard, cyberpunk terminal, or imitation of an official service.

Favor restrained geometry, clear hierarchy, dense-but-readable information, and functional status indicators. Visual polish should help operators understand system state, not decorate it.

### 4.2 Shared core palette

Use the same semantic palette as the client so both products are recognizable as one project. The server may use a more neutral, lower-saturation presentation, but must not introduce a separate brand identity.

| Token | Hex | Intended use |
|---|---:|---|
| `background` | `#101820` | Main background |
| `surface` | `#17232D` | Cards and panels |
| `surface-raised` | `#202F3B` | Menus, dialogs, elevated panels |
| `border` | `#344653` | Dividers and outlines |
| `text-primary` | `#EAF0F3` | Primary text |
| `text-secondary` | `#A7B6C0` | Supporting text |
| `accent` | `#43C6D9` | Links, selected navigation, primary actions |
| `accent-quiet` | `#245E69` | Subtle accent surfaces |
| `success` | `#54B68A` | Healthy or successful state |
| `warning` | `#E2AD62` | Degraded, caution, or attention state |
| `danger` | `#D97777` | Failure or destructive action |

Do not use a colored status badge without a text label or other distinguishable cue. Do not treat “running” as equivalent to “healthy”.

### 4.3 Typography and visual density

- Prefer a readable system sans-serif for UI and documentation graphics.
- Use monospace for logs, protocol identifiers, endpoints, ports, IDs, hashes, and configuration keys.
- Dense tables are acceptable in operator tools, but preserve row spacing, alignment, and readable text sizes.
- Do not bundle fonts or icon sets without reviewing their licenses.
- Avoid decorative terminal typography, glitch effects, excessive all-caps labels, and animated backgrounds.

### 4.4 Logo and iconography

Use the shared REA-IW5 project mark: an original, restrained geometric symbol suggesting connected nodes, routing, or service boundaries. A subtle reference to “IW5” is acceptable if it does not imitate game branding.

Rules:

- Do not copy or trace Activision, Infinity Ward, Call of Duty, Modern Warfare, Steam, AlterWare, or SAPIE logos.
- Do not use game art, weapon silhouettes, military insignia, or extracted game assets.
- Prefer a simple SVG mark that works in monochrome and at small sizes.
- Use icons to identify actual service categories or operational states, not to imply capabilities that do not exist.
- If no approved mark exists, use the text wordmark “REA-IW5” rather than inventing an elaborate emblem.

## 5. Operator experience

### 5.1 Primary questions

Every operator-facing interface or status page should help answer:

- Is the process running?
- Is each configured listener bound and reachable from its intended network?
- Which service is healthy, degraded, unavailable, or unverified?
- Which configuration is active?
- Where are logs and diagnostics available?
- What changed, and what action is safe to take next?

Do not show a single green “Online” indicator when only the process itself is running. Report process state, listener state, dependency state, and end-to-end checks separately where possible.

### 5.2 Service labels

Use labels that describe the actual role:

- **Game-services listener** — the listener handling the relevant game-service protocol.
- **Master-server endpoint** — discovery or listing endpoint, if present.
- **Admin API** — privileged management interface.
- **Health endpoint** — health/readiness reporting endpoint.
- **SAPIE adapter** — only an implemented integration component.
- **Dedicated game server** — external or separately managed gameplay process.

Do not use generic labels such as “Demonware port” or “Steam port” unless the protocol and role are confirmed and documented.

### 5.3 Configuration and secrets

Configuration must be explicit, documented, and reproducible.

- Document each setting's name, type, default, accepted values, and effect.
- Distinguish bind addresses from advertised/public addresses.
- Distinguish internal listener ports from externally reachable ports.
- Document transport and protocol for every exposed listener.
- Validate configuration at startup and report actionable errors.
- Avoid silently falling back to insecure or unintended values.
- Never commit real credentials, private keys, tokens, or production connection details.
- Never print passwords, session tokens, admin tokens, or secret material in logs.
- Redact secret-bearing values in diagnostics and configuration dumps.
- Keep administrative interfaces loopback-bound or otherwise access-controlled by default, unless the implementation and deployment requirements explicitly justify broader exposure.
- Clearly label development-only settings and unsafe overrides.

Do not claim a secure deployment merely because secrets are redacted. Security claims must match the implemented controls and documented threat model.

### 5.4 Health, logs, and errors

Use precise states:

- `Starting`
- `Ready`
- `Degraded`
- `Unavailable`
- `Stopped`
- `Unknown`

Use `Ready` only when the service's readiness criteria are satisfied. Use `Healthy` only when the relevant health check actually passed. A bound socket alone does not prove protocol compatibility or end-to-end operation.

Logs should be:

- Structured where practical.
- Consistent in timestamp format and severity.
- Clear about the component and operation involved.
- Free of credentials and unnecessary personal data.
- Useful without exposing internal secrets.

Use standard severity names such as `DEBUG`, `INFO`, `WARN`, and `ERROR`. Do not log every packet payload by default. Any verbose protocol tracing should be opt-in, clearly marked, and scrub sensitive fields where possible.

An error should identify the affected component, the failed operation, and the useful next diagnostic step. Avoid vague messages such as “Demonware failed” when the actual failure is a DNS lookup, socket bind, handshake, parser rejection, or authentication error.

## 6. Voice and documentation style

The server voice is **precise, calm, operational, and evidence-led**.

Prefer:

- “The game-services listener is bound to `127.0.0.1:PORT`.”
- “The master-server endpoint is not configured.”
- “Authentication succeeded; the requested service is not implemented.”
- “This protocol path is experimental and has not been verified against the game client.”

Avoid:

- “Everything is fully emulated” unless that statement is demonstrably true.
- “Military-grade security” or similar unsupported claims.
- “Production ready” without an explicit release gate and operational evidence.
- Marketing language that obscures which protocols are implemented.
- Calling a service healthy merely because its process has not exited.

Use sentence case for headings. Prefer tables for configuration references and protocol support matrices. Define acronyms on first use. Keep code identifiers unchanged when documenting actual implementation names.

## 7. Compatibility claims and support matrix

Maintain an explicit compatibility matrix in the server documentation. For each service or protocol path, use one of these states:

- **Implemented:** code exists, but may not yet have meaningful test coverage.
- **Unit tested:** isolated tests cover the behavior.
- **Integration tested:** interacting components have been tested together.
- **Game verified:** the behavior has been exercised with the actual target game/client in a controlled environment.
- **Experimental:** behavior is incomplete, inferred, or subject to change.
- **Not implemented:** no working implementation exists.

Never promote a feature from one state to another based only on successful compilation or a mock test.

For each compatibility claim, record the tested client/build, protocol path, test environment, and known limitations where applicable. A passing SAPIE test does not prove Demonware compatibility; a passing mock-server test does not prove compatibility with the actual game.

## 8. Naming and terminology

Use these spellings consistently:

| Preferred | Avoid |
|---|---|
| REA-IW5 Server | REA Demonware, official IW5 server |
| private IW5 services | official services |
| game-services backend | master server when the role is broader |
| master server | Demonware master (unless that exact service is verified) |
| SAPIE integration / SAPIE adapter | SAPIE Demonware replacement |
| compatibility service | full emulator, unless complete scope is demonstrated |
| dedicated game server | backend server when referring to the gameplay host |

Preserve upstream project names, protocol names, source identifiers, and license notices. Do not rename third-party components to make them appear to be native REA-IW5 components.

## 9. Repository presentation and release materials

- The README must state what the server does, what it does not do, and which protocols/listeners it implements.
- Put a concise architecture overview near the top of the documentation.
- Document ports, bind addresses, advertised addresses, transports, and firewall requirements accurately.
- Provide configuration examples with fake credentials and safe sample values.
- Clearly separate local development instructions from deployment instructions.
- Show real screenshots or label mockups as mockups.
- Do not invent uptime, throughput, player counts, compatibility percentages, benchmarks, or security certifications.
- Do not expose real IP addresses, tokens, keys, or private deployment topology in screenshots and examples.
- Attribute upstream projects and preserve their license and NOTICE files.
- Describe SAPIE as an independent upstream project; do not imply ownership, endorsement, or official integration without evidence.

## 10. Agent workflow and acceptance checklist

Before making branding, documentation, or operator-UI changes:

1. Read this file and inspect the existing interface and repository conventions.
2. Verify the actual service behavior before naming or describing it.
3. Reuse shared project tokens and components where practical.
4. Keep service boundaries explicit in labels, diagrams, and configuration.
5. Check status semantics: process, listener, dependency, and protocol health must not be conflated.
6. Check keyboard access, contrast, and text readability for any UI.
7. Check logs and examples for secrets and private deployment details.
8. Update compatibility claims only when supported by recorded test evidence.

A change is not complete until:

- Naming and service boundaries are accurate.
- No official affiliation is implied.
- Compatibility claims match the evidence ledger and test results.
- Configuration defaults and network exposure are described honestly.
- Secrets are not exposed.
- Health indicators reflect real checks.
- Upstream attribution and licenses are preserved.

## 11. Final rule

**Operational truth is the brand.** A precise “not implemented” is better than an impressive but misleading compatibility claim.
