# AGENTS-BRANDING.md — REA-IW5 Client

> Agent instructions for product identity, interface design, visual assets, and user-facing language.
> This file governs the client repository. Follow it whenever creating or changing the launcher, client UI, icons, screenshots, documentation, or other user-facing materials.

## 1. Product identity

**Project / umbrella name:** REA-IW5  
**Product name:** REA-IW5 Client  
**Descriptor:** A configurable client for privately hosted IW5 environments.

Use **REA-IW5 Client** on first mention in formal documentation. After that, use **the client** or **REA-IW5** where the context is unambiguous.

The product is an independent community project. It is not an official product of Activision, Infinity Ward, Valve, Steam, AlterWare, or any other game, platform, or upstream project owner. Do not use language, layouts, or imagery that could imply endorsement or official status.

Do not invent an expansion for “REA”. Treat it as a project name unless the maintainers explicitly define it.

## 2. Positioning and promise

The client should feel like a dependable, configurable connection point between the player and a privately operated IW5 environment.

Prioritize these qualities, in order:

1. **Clarity:** users can understand which profile, endpoint, and services they are using.
2. **Control:** configuration is visible, explicit, and reversible.
3. **Reliability:** connection state, errors, and diagnostics are understandable.
4. **Restraint:** the interface stays focused on launching, configuring, and diagnosing the client.

Use factual language. Do not promise universal compatibility, seamless setup, improved performance, anonymity, complete offline operation, or security properties unless they are implemented and verified.

Preferred description:

> REA-IW5 Client is an independent, configurable client for connecting to privately hosted IW5 services.

Avoid claims such as “the official IW5 client”, “full Demonware replacement”, “works with every server”, or “zero configuration”.

## 3. Relationship to other components

Keep these concepts distinct in names, diagrams, settings, and explanations:

- **REA-IW5 Client:** the player-facing application and its local configuration.
- **REA-IW5 Server / Services:** the separately operated backend. Do not describe it as part of the client process unless it actually is.
- **Master server:** discovery, registration, or listing functionality only where the implementation verifies that role.
- **Game-services backend:** authentication, sessions, stats, or other game-facing services as individually implemented.
- **SAPIE:** a separate Steam API replacement project. Describe an integration as “SAPIE integration” only where a real, tested integration exists. Do not present SAPIE as synonymous with Demonware.
- **Dedicated game server:** the process that hosts gameplay. Do not conflate it with the master server or the compatibility backend.

Use “Demonware-compatible” only for specific, implemented, tested protocol behavior. State the verified scope; never imply complete service equivalence based on partial support.

## 4. Visual identity

### 4.1 Overall direction

Use a **technical, modern, quietly confident** visual language. The client should look like a polished desktop utility, not a military game overlay, hacker terminal, esports team, or imitation of an official Call of Duty launcher.

The visual identity should suggest connection, routing, configuration, and dependable infrastructure. Favor clean geometry, deliberate spacing, legible labels, and restrained accents.

### 4.2 Core palette

Use these as design tokens. Small adjustments are allowed when required for contrast or platform integration, but do not introduce a competing palette.

| Token | Hex | Intended use |
|---|---:|---|
| `background` | `#101820` | Main dark background |
| `surface` | `#17232D` | Cards, panels, navigation |
| `surface-raised` | `#202F3B` | Menus, dialogs, elevated panels |
| `border` | `#344653` | Dividers and subtle outlines |
| `text-primary` | `#EAF0F3` | Primary text |
| `text-secondary` | `#A7B6C0` | Supporting text |
| `accent` | `#43C6D9` | Primary action, selected state, links |
| `accent-quiet` | `#245E69` | Subtle accent backgrounds |
| `success` | `#54B68A` | Confirmed healthy/success states |
| `warning` | `#E2AD62` | Warnings and caution states |
| `danger` | `#D97777` | Errors and destructive actions |

Use the accent sparingly. Do not use color as the only way to communicate state; pair it with text, an icon, or another visual cue.

A light theme may be added, but it must use the same semantic tokens and hierarchy rather than becoming a separately branded design.

### 4.3 Typography

- Prefer the platform system UI font stack for application UI.
- Use a neutral sans-serif for headings and body copy.
- Use a readable monospace face for endpoints, IDs, ports, hashes, logs, and configuration values.
- Do not bundle or redistribute fonts without checking their licenses.
- Avoid all-caps paragraphs, condensed military fonts, distressed type, and decorative display fonts.

### 4.4 Logo and iconography

Create an original, simple mark based on **connected nodes, a route, or a signal path**. A subtle geometric reference to “IW5” is acceptable, but the mark must remain recognizable without game artwork.

Rules:

- Do not copy or trace Activision, Infinity Ward, Call of Duty, Modern Warfare, Steam, AlterWare, or SAPIE logos.
- Do not use game character art, weapon silhouettes, faction emblems, official game title treatments, or extracted game assets as branding.
- Prefer a simple SVG mark that works in monochrome and at small sizes.
- Use one consistent icon family and consistent stroke weight throughout the UI.
- Icons must be accompanied by labels or accessible names when their meaning is not universally obvious.

If no approved project logo exists, use a clean text wordmark (“REA-IW5”) rather than inventing an elaborate emblem.

## 5. Interface principles

### 5.1 Information hierarchy

The primary screen should answer, without guesswork:

- Which profile is selected?
- Which environment or server is configured?
- Is the client ready, connecting, connected, or disconnected?
- What action can the user take next?

Keep advanced settings available but visually secondary. Do not put raw protocol details in the main player workflow unless they are needed to resolve a problem.

### 5.2 Configuration

Use consistent, descriptive labels:

- **Profile** — a named collection of connection settings.
- **Environment** — the selected target, such as local, LAN, or custom, if those modes are implemented.
- **Master server** — only the discovery/listing endpoint.
- **Game services** — the separate backend endpoint or service group, when applicable.
- **Dedicated server** — the gameplay host.

Do not use “server address” when multiple independent endpoints are involved. Label each endpoint by its actual role.

Configuration UX must:

- Show defaults and explain where they come from.
- Validate values before saving or connecting.
- Distinguish an empty value, an invalid value, and an unreachable endpoint.
- Avoid silently replacing a user's custom endpoint.
- Provide an obvious way to restore defaults, with confirmation when user data could be lost.
- Never display passwords, session tokens, API keys, or other secrets in plain text after entry unless the user explicitly requests a reveal action.

### 5.3 Status and diagnostics

Use precise status language:

- `Not configured`
- `Ready`
- `Connecting`
- `Connected`
- `Connection failed`
- `Unavailable`
- `Unknown`

Only say `Connected` when the relevant connection has actually been established. A successful DNS lookup or open TCP socket does not prove that authentication or the game service is working.

Errors should state:

1. What failed.
2. Which component or endpoint was involved.
3. What the user can check next, where known.

Do not expose stack traces or sensitive values in the normal player-facing UI. Provide a deliberate diagnostics view or export for technical details, with secrets redacted.

### 5.4 Accessibility and motion

- Maintain readable contrast; target WCAG 2.2 AA contrast for text and controls.
- Support keyboard navigation and visible focus indicators.
- Give controls meaningful accessible names and labels.
- Do not rely on color alone for connection state.
- Respect reduced-motion preferences.
- Avoid flashing, pulsing, or continuously animated decoration.

## 6. Voice and writing style

The client voice is **calm, direct, helpful, and technically honest**.

Prefer:

- “Could not reach the game-services endpoint.”
- “Check the address and port, then try again.”
- “This profile uses a custom master-server endpoint.”
- “The server accepted the connection; authentication has not yet completed.”

Avoid:

- “Connection totally failed!!!”
- “Military-grade”, “elite”, “ultimate”, or other unsupported promotional language.
- Jokes or blame in error messages.
- Calling users “noobs”, “operators”, or similar roleplay labels.
- Describing unimplemented settings as if they work.

Use sentence case for headings, buttons, and menu items. Keep labels short and consistent. Explain specialist terminology the first time it appears in user documentation.

## 7. Naming and terminology

Use these spellings consistently:

| Preferred | Avoid |
|---|---|
| REA-IW5 Client | REA Client, IW5 Launcher (unless it is specifically a launcher) |
| REA-IW5 Server | Demonware server (unless that exact role is implemented and verified) |
| game-services backend | backend server when the role is ambiguous |
| master server | masterserver, lobby server (unless it is actually a lobby service) |
| SAPIE integration | SAPIE Demonware, Steam/Demonware bridge (unless technically accurate and verified) |
| profile | preset, config slot (unless that is the actual UI concept) |

Do not rename protocols, upstream projects, executables, or libraries merely to make them fit the brand. Preserve upstream names where attribution or technical accuracy requires them.

## 8. Documentation, screenshots, and release presentation

- Use the product name and descriptor consistently in the README, About screen, package metadata, and screenshots.
- Explain the client/server separation in architecture and setup documentation.
- Screenshots must come from the actual application or be clearly labeled as mockups.
- Never fabricate connection states, server counts, player counts, benchmark results, compatibility badges, or release status.
- Do not show real credentials, private IPs, personal usernames, or live session tokens in screenshots or examples.
- Use neutral sample values such as `127.0.0.1`, `example.invalid`, and clearly fake account names.
- State known limitations visibly rather than hiding them in promotional copy.

## 9. Agent workflow and acceptance checklist

Before making a branding or UI change:

1. Read this file and inspect the existing design before replacing it.
2. Reuse existing components and tokens where practical.
3. Make the smallest coherent change; do not redesign unrelated screens.
4. Check light/dark behavior if both themes exist.
5. Check keyboard focus, contrast, labels, and narrow-window behavior.
6. Verify every displayed setting, status, and feature against actual implementation.
7. Update screenshots and documentation only when the rendered product actually changed.

A change is not complete until:

- Product naming and terminology are consistent.
- No official affiliation is implied.
- No unsupported compatibility or security claim is introduced.
- Secrets and private connection details are not exposed.
- UI states accurately reflect real application state.
- Accessibility basics remain intact.

## 10. Final rule

**Clarity and trust are the brand.** Do not sacrifice accuracy, usability, or user control for visual effects or marketing language.
